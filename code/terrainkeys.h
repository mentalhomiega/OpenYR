/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/TerrainType and src/Ext/Tiberium, GPL-3.0-only.
#pragma once

#include "keytable.h"
#include "ramp.hh"
#include "rgb.h"

#include <optional>
#include <vector>

class AnimTypeClass;
class CellClass;
class CRCEngine;
class ObjectClass;
class ParticleTypeClass;
class SaveStreamClass;
class TerrainClass;
class TerrainTypeClass;
class TiberiumClass;


/*
 * The keys that Phobos adds for the terrain types: what a tree drops, how it looks when it is hurt or falls, and whether
 * objects drive over it and structures replace it. Every default keeps the tree as it is without the key.
 */
struct TerrainTypeKeys
{
	std::optional<int> OreType;
	std::optional<int> OreRange;
	// The stage of a new patch and the patches of one animation: a number, or the two ends of a random range.
	std::vector<int> OreStage;
	std::vector<int> OreCells;
	ParticleTypeClass const * OreParticle = nullptr;

	TypeList<AnimTypeClass const *> DestroyAnims;
	KeyTable::Sound DestroySound;
	KeyTable::Sound CrumblingSound;
	std::optional<RGBClass> MinimapColor;
	std::optional<bool> IsPassable;
	std::optional<bool> IsBuildable;
	bool HasDamagedFrames = false;
	bool HasCrumblingFrames = false;
	std::optional<int> AnimationLength;

	bool Sets_Ore(void) const {return(OreType || OreRange || !OreStage.empty() || !OreCells.empty());}

	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("SpawnsTiberium.Type", self.OreType);
		visit("SpawnsTiberium.Range", self.OreRange);
		visit("SpawnsTiberium.GrowthStage", self.OreStage);
		visit("SpawnsTiberium.CellsPerAnim", self.OreCells);
		visit("SpawnsTiberium.Particle", self.OreParticle);
		visit("DestroyAnim", self.DestroyAnims);
		visit("DestroySound", self.DestroySound);
		visit("CrumblingSound", self.CrumblingSound);
		visit("MinimapColor", self.MinimapColor);
		visit("IsPassable", self.IsPassable);
		visit("CanBeBuiltOn", self.IsBuildable);
		visit("HasDamagedFrames", self.HasDamagedFrames);
		visit("HasCrumblingFrames", self.HasCrumblingFrames);
		visit("AnimationLength", self.AnimationLength);
	}
};


// The [General] and [AudioVisual] keys for all terrain types.
struct TerrainGlobalKeys
{
	bool IsTreePassable = false;
	bool IsTreeBuildable = false;
	bool IsOreTreePassable = false;
	bool IsOreTreeBuildable = false;
	// Without the key a tree shows its damage at ConditionYellow.
	std::optional<double> ConditionYellow;

	void Read(CCINIClass const & ini);
	void Serialize(SaveStreamClass & stream);
};


// The keys for the kinds of ore.
struct TiberiumKeys
{
	std::optional<RGBClass> MinimapColor;
	bool IsOnRamps = false;

	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("MinimapColor", self.MinimapColor);
		visit("AllowRamps", self.IsOnRamps);
	}
};


bool Terrain_Is_Passable(TerrainTypeClass const & type);
bool Terrain_Is_Passable(ObjectClass const * object);
bool Terrain_Is_Buildable(TerrainTypeClass const & type);

// The terrain object of the cell that a structure or a wall may replace, or NULL.
TerrainClass * Buildable_Terrain(CellClass const & cell);

// Takes a terrain object off the map.
void Remove_Terrain(TerrainClass * terrain);

// Does an animated terrain type that spawns no ore start its animation over?
bool Terrain_Animation_Repeats(TerrainTypeClass const & type);

// The frames of one run of the animation of an animated terrain type, for artwork with that many frames.
int Terrain_Animation_Length(TerrainTypeClass const & type, int frame_count);

// The frame to draw of a terrain object.
int Terrain_Frame(TerrainClass const & terrain);

// Whether the crumbling of a terrain object has shown its last frame.
bool Terrain_Crumble_Done(TerrainClass const & terrain, int frame_count);

// Plays DestroyAnim and DestroySound.
void Play_Terrain_Destruction(TerrainClass const & terrain);

// Lets a terrain object that spawns ore do so, as the SpawnsTiberium keys say.
void Spawn_Terrain_Ore(TerrainClass const & terrain);

// Whether ore of a kind, or of any kind without one, can lie on a slope: on level ground always, and on the four straight
// slopes when the kind has AllowRamps and artwork for them.
bool Ore_Allowed_On_Ramp(TiberiumClass const * tiberium, RampType ramp);
