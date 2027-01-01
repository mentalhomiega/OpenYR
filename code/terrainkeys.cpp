/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/TerrainType and src/Ext/Tiberium, GPL-3.0-only.

#include "always.h"

#include "terrainkeys.h"

#include "_map.h"
#include "_rules.h"
#include "autotest.h"
#include "cell.h"
#include "cellspread.h"
#include "globals.h"
#include "map.h"
#include "overtype.h"
#include "partsys.h"
#include "ptype.h"
#include "phobosobject.h"
#include "rules.h"
#include "savestream.h"
#include "scenario.h"
#include "shapeset.h"
#include "terrain.h"
#include "terrtype.h"
#include "tiberium.h"
#include "voc.h"

#include <algorithm>


void TerrainGlobalKeys::Read(CCINIClass const & ini)
{
	static char const * const GENERAL = "General";

	IsTreePassable = ini.Get_Bool(GENERAL, "Terrain.IsPassable", IsTreePassable);
	IsTreeBuildable = ini.Get_Bool(GENERAL, "Terrain.CanBeBuiltOn", IsTreeBuildable);
	IsOreTreePassable = ini.Get_Bool(GENERAL, "Tibtree.IsPassable", IsOreTreePassable);
	IsOreTreeBuildable = ini.Get_Bool(GENERAL, "Tibtree.CanBeBuiltOn", IsOreTreeBuildable);
	KeyTable::Reader{ini, "AudioVisual"}("ConditionYellow.Terrain", ConditionYellow);
}


void TerrainGlobalKeys::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(IsTreePassable);
	stream.Serialize(IsTreeBuildable);
	stream.Serialize(IsOreTreePassable);
	stream.Serialize(IsOreTreeBuildable);
	stream.Serialize(ConditionYellow);
}


bool Terrain_Is_Passable(TerrainTypeClass const & type)
{
	return(type.PhobosKeys.IsPassable.value_or(type.IsTiberiumSpawn ? Rule->TerrainKeys.IsOreTreePassable : Rule->TerrainKeys.IsTreePassable));
}


bool Terrain_Is_Passable(ObjectClass const * object)
{
	return(object != NULL && object->RTTI == RTTI_TERRAIN && Terrain_Is_Passable(*static_cast<TerrainClass const *>(object)->Class));
}


bool Terrain_Is_Buildable(TerrainTypeClass const & type)
{
	return(type.PhobosKeys.IsBuildable.value_or(type.IsTiberiumSpawn ? Rule->TerrainKeys.IsOreTreeBuildable : Rule->TerrainKeys.IsTreeBuildable));
}


TerrainClass * Buildable_Terrain(CellClass const & cell)
{
	TerrainClass * const terrain = cell.Cell_Terrain();
	return(terrain != NULL && Terrain_Is_Buildable(*terrain->Class) ? terrain : NULL);
}


void Remove_Terrain(TerrainClass * terrain)
{
	if (terrain == NULL) {
		return;
	}
	AUTOTEST_LOG("terrain %s at %d,%d is removed\n", terrain->Class->Name(), terrain->Get_Cell().X, terrain->Get_Cell().Y);
	terrain->Detach_All();
	terrain->Limbo();
	terrain->Delete_Me();
}


bool Terrain_Animation_Repeats(TerrainTypeClass const & type)
{
	// PHOBOS-GATE: Phobos does this for every type, so add "|| Are_Phobos_Rules()" here.
	return(type.PhobosKeys.AnimationLength || type.PhobosKeys.HasDamagedFrames || type.PhobosKeys.HasCrumblingFrames);
}


int Terrain_Animation_Length(TerrainTypeClass const & type, int frame_count)
{
	return(type.PhobosKeys.AnimationLength.value_or(frame_count / (type.PhobosKeys.HasDamagedFrames ? 4 : 2)));
}


// The first frame of the crumbling artwork, which follows the whole and the damaged frames.
static int First_Crumbling_Frame(TerrainTypeClass const & type, int frame_count)
{
	if (!type.IsAnimated) {
		return(0);
	}
	return(Terrain_Animation_Length(type, frame_count) * (type.PhobosKeys.HasDamagedFrames ? 2 : 1));
}


int Terrain_Frame(TerrainClass const & terrain)
{
	TerrainTypeClass const & type = *terrain.Class;
	TerrainTypeKeys const & keys = type.PhobosKeys;
	bool const damaged = keys.HasDamagedFrames && terrain.Get_Health_Ratio() <= Rule->TerrainKeys.ConditionYellow.value_or(Rule->ConditionYellow);
	ShapeSet const * const shape = (ShapeSet const *)type.Get_Image_Data();
	int const count = shape != NULL ? shape->Get_Count() : 0;

	if (type.IsAnimated) {
		if (keys.HasCrumblingFrames && terrain.IsCrumbling) {
			return(First_Crumbling_Frame(type, count) + 1 + terrain.Fetch_Stage());
		}
		return(terrain.Fetch_Stage() + (damaged ? Terrain_Animation_Length(type, count) : 0));
	}
	if (terrain.IsCrumbling) {
		return(terrain.Fetch_Stage() + 1);
	}
	return(damaged || terrain.Strength < 2 ? 1 : 0);
}


bool Terrain_Crumble_Done(TerrainClass const & terrain, int frame_count)
{
	TerrainTypeKeys const & keys = terrain.Class->PhobosKeys;
	if (!keys.HasCrumblingFrames) {
		return(terrain.Fetch_Stage() == frame_count - 1);
	}
	int const first = terrain.Class->IsAnimated ? First_Crumbling_Frame(*terrain.Class, frame_count) : (keys.HasDamagedFrames ? 1 : 0);
	return(terrain.Fetch_Stage() + first + 1 >= frame_count / 2);
}


void Play_Terrain_Destruction(TerrainClass const & terrain)
{
	TerrainTypeKeys const & keys = terrain.Class->PhobosKeys;
	Coord const where = terrain.Get_Coord();
	if (keys.DestroySound.Voc != VOC_NONE) {
		Sound_Effect((VocType)keys.DestroySound.Voc, where);
	}
	if (keys.DestroyAnims.Count() > 0) {
		Play_Random_Anim(keys.DestroyAnims, where, NULL);
		AUTOTEST_LOG("terrain %s plays its DestroyAnim\n", terrain.Class->Name());
	}
}


// One number, or a random one from two.
static int Roll(std::vector<int> const & range, int fallback)
{
	if (range.empty()) {
		return(fallback);
	}
	return(range.size() < 2 || range[0] >= range[1] ? range[0] : Scen->RandomNumber(range[0], range[1]));
}


// Puts one patch on a random free cell within the range. Returns whether there was one.
static bool Spawn_One_Patch(Cell const & origin, TerrainTypeClass const & type)
{
	TerrainTypeKeys const & keys = type.PhobosKeys;
	TiberiumType const kind = (TiberiumType)keys.OreType.value_or(type.TiberiumToSpawn);
	if (kind < 0 || kind >= Tiberiums.Count()) {
		return(false);
	}
	TiberiumClass * const tiberium = Tiberiums[kind];
	int const count = CellSpread::Count(std::max(keys.OreRange.value_or(1), 0));
	int const start = Scen->RandomNumber(0, count - 1);

	for (int index = 0; index < count; index++) {
		CellSpread::Offset const & offset = CellSpread::Table[(index + start) % count];
		Cell const where((short)(origin.X + offset.X), (short)(origin.Y + offset.Y));
		if (!Map.In_Radar(where) || !Map[where].Can_Tiberium_Germinate(tiberium)) {
			continue;
		}
		int const last = tiberium->FrameCount - 1;
		int const stage = std::clamp(Roll(keys.OreStage, 3), 0, last);
		bool const placed = Map[where].Place_Tiberium(kind, stage);
		if (placed && stage >= last) {
			tiberium->Queue_Spread(where);
		}
		AUTOTEST_LOG("terrain %s at %d,%d puts ore %d of stage %d on %d,%d: %d\n", type.Name(), origin.X, origin.Y, kind, stage, where.X, where.Y, placed);
		return(placed);
	}
	return(false);
}


void Spawn_Terrain_Ore(TerrainClass const & terrain)
{
	TerrainTypeClass const & type = *terrain.Class;
	TerrainTypeKeys const & keys = type.PhobosKeys;
	if (keys.Sets_Ore()) {
		int const patches = Roll(keys.OreCells, 1);
		for (int patch = 0; patch < patches && Spawn_One_Patch(terrain.Get_Cell(), type); patch++) {
		}
	} else {
		Map[terrain.Get_Coord()].Spread_Tiberium(true);
	}
	if (keys.OreParticle != NULL && GasSystem != NULL) {
		GasSystem->Spawn_Particle(const_cast<ParticleTypeClass *>(keys.OreParticle), terrain.Get_Coord());
	}
}


static bool Has_Ramp_Art(TiberiumClass const & tiberium)
{
	if (tiberium.Overlay == NULL) {
		return(false);
	}
	int const overlay = tiberium.Overlay->HeapID + tiberium.Variety;
	return(overlay < OverlayTypes.Count() && OverlayTypes[overlay]->IsTiberium);
}


static bool Allows_Ramps(TiberiumClass const & tiberium)
{
	return(tiberium.PhobosKeys.IsOnRamps && Has_Ramp_Art(tiberium));
}


bool Ore_Allowed_On_Ramp(TiberiumClass const * tiberium, RampType ramp)
{
	if (ramp == RAMP_NONE) {
		return(true);
	}
	if (ramp > RAMP_SOUTH) {
		return(false);
	}
	if (tiberium != NULL) {
		return(Allows_Ramps(*tiberium));
	}
	for (int index = 0; index < Tiberiums.Count(); index++) {
		if (Allows_Ramps(*Tiberiums[index])) {
			return(true);
		}
	}
	return(false);
}
