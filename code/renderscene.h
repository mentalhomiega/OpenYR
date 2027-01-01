/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "coord.h"
#include "point.h"

#include "do.hh"
#include "draw.hh"
#include "facing.h"
#include "visual.hh"

#include <cstddef>
#include <vector>

class AnimTypeClass;
class ConvertClass;
class InfantryTypeClass;
class ObjectClass;
class ShapeSet;
class TerrainTypeClass;

// The render scene (docs/PERF_REWORKS.md, rework C, stage 2). The scene holds one render item for each game object
// of a converted kind, with every value the draws of that kind read. The game fills the items at the end of each
// game frame, and the draws of a converted kind read the item and the object's type, never the object.
//
// A fill leaves the item of an object alone unless the object says a value its draws read has changed
// (ObjectClass::Render_Changed), or a value outside the objects has (RenderScene_Cells_Relit). A change that
// reports neither leaves a stale item, which the render item check (rendercheck.h) finds.

// What every render item holds.
struct RenderItem
{
	// Names the object the item was filled from. A draw compares the pointer and never follows it.
	ObjectClass const * Owner = NULL;

	// The object asked for a redraw since the fill before. The fill clears the object's own request.
	bool IsToDisplay = false;

	// The object was out of the view at the fill, so of the values below only its place is filled. The fill is made
	// up when a draw asks for the item with the place in view (RenderScene_Anim, RenderScene_Infantry).
	bool IsPlaceOnly = false;
};

// What the draws of a terrain object read (TerrainClass::Fill_Render).
struct TerrainRenderItem : RenderItem
{
	TerrainTypeClass const * Class = NULL;

	// Where the picture is centred: on the map, and in map pixels with the type's YDrawFudge added.
	Coord Place;
	Point2D MapPixel;
	int Height = 0;

	// The frame of the type's shape file.
	int Frame = 0;

	// The drawer of the object's cell, and the brightness the cell gives this type.
	ConvertClass * CellDrawer = NULL;
	int Brightness = 0;
	// The cell's light without the ambient light, and what the cell scales the sum by, for a draw at the light
	// level a deferred fade keeps (layerfade.h).
	int LightBase = 0;
	int LightIntensity = 0;

	bool IsAnimating = false;
	// Down on the map and out of limbo.
	bool IsPlaced = false;
	bool IsActive = false;
	// Under the player's fog; filled only for an animating object, the only kind the fog hides.
	bool IsFogged = false;
};

// What the draws of an animation read (AnimClass::Fill_Render).
struct AnimRenderItem : RenderItem
{
	AnimTypeClass const * Class = NULL;

	// Where the picture is centred and how high, with the place and height of the object the animation is
	// attached to added.
	Coord Place;
	int Height = 0;
	// The height above the ground, filled only for a bouncing animation.
	int HeightAboveGround = 0;
	// The object the animation is attached to; the picture follows its blended place between game frames.
	ObjectClass const * AttachedTo = NULL;
	// The pixels an attached effect moves the picture by.
	Point2D DrawOffset;

	// The stage of the animation, the game frames one stage lasts and the game frames played so far.
	int Stage = 0;
	int Rate = 0;
	int Elapsed = 0;

	ShapeFlags_Type ShapeFlags = SHAPE_NORMAL;
	int ZAdjust = 0;
	int TranslucencyLevel = 0;

	// AnimClass::Draw_Converter and the light the picture is drawn at.
	ConvertClass * Drawer = NULL;
	int Brightness = 0;
	unsigned char EmissiveStrength = 0;

	// On a cloaked object, where Translucency.Cloaked holds.
	bool IsOnCloaked = false;

	// Waiting for its start delay to run out.
	bool IsDelayed = false;
	bool IsInLimbo = false;
	// Invisible, a psychic warning the player may not see, or the animation of a building under the fog.
	bool IsHidden = false;
	// An animation that lifts the fog, on a cell under the player's fog.
	bool IsHeldByFog = false;
	bool IsUnderTemporal = false;
	bool IsBouncing = false;
	bool IsFalling = false;
};

// What the draws of a soldier read (InfantryClass::Fill_Render). The body, its shadow and the parachute are drawn from
// the item; the draws after the body (selection, health bar, pips, insignia) still read the soldier.
struct InfantryRenderItem : RenderItem
{
	InfantryTypeClass const * Class = NULL;

	// Where the soldier is drawn and where it was drawn a game frame before; a draw between two game frames
	// takes a place between the two (ObjectClass::Render_Blend_Offset_Between).
	Coord Place;
	Coord PreviousPlace;

	bool IsInLimbo = false;
	// Under the player's fog of war, which hides the soldier.
	bool IsFogged = false;
	// Inside a tube, where the soldier is listed as clickable and not drawn.
	bool IsInTube = false;
	bool IsInTransport = false;

	int Height = 0;
	int HeightAGL = 0;
	// How far an ion blast has moved the soldier's picture up the screen.
	int IonBlastOffset = 0;
	// The soldier's shape file, which a disguise or a web changes, and the depth adjustment of its cell.
	ShapeSet const * Image = NULL;
	int ZAdjust = 0;
	// What ZAdjust was worked out from (InfantryClass::Cached_Z_Adjust), which stays while none of it changes.
	struct ZAdjustKey
	{
		Cell Position;
		Cell Placed;
		int Facing = -1;
		bool IsOnBridge = false;
		unsigned Stamp = 0;
	} ZAdjustFrom;
	int ZAdjustRest = 0;
	bool IsZAdjustKnown = false;

	// The brightness the body is drawn at, after a flash, the Iron Curtain and a tint. A soldier on a bridge or
	// under one is lit differently from one on the ground.
	int Brightness = 0;
	// How high the soldier's blob shadow stands above the ground, and the height its depth is worked out from.
	int ShadowHeight = 0;
	int PlaceZ = 0;

	// What the cloak makes of the body, and the drawer, which a house colour, a tint and a disguise choose.
	VisualType Visual = VISUAL_NORMAL;
	bool IsCloakStaged = false;
	bool IsWarpFading = false;
	// How see-through a disguise that blinks is, as shape flags.
	int DisguiseShimmer = 0;
	ConvertClass * Drawer = NULL;

	// A soldier dropped by parachute: the shadow's offset and the picture's frame come from the locomotion.
	bool IsParachuting = false;
	Point2D ChuteShadowOffset;
	int ChuteFrame = 0;
	int ChuteBrightness = 0;

	// What picks the frame: the sequence, its stage, the facing the soldier is turning through (a draw between
	// game frames reads it part way) and the direction to the target for a jump jet that keeps it.
	DoType Doing = DO_NOTHING;
	int Stage = 0;
	FacingClass Facing;
	bool IsFacingTarget = false;
	int TargetFacing = 0;
};

// The items of one kind. An object keeps the place of its item in ObjectClass::RenderItem, and the item stays
// there from one fill to the next until the object is forgotten.
template <typename Item>
class RenderItemList
{
	public:
		void Clear(void);
		std::size_t Count(void) const {return(Items.size() - Free.size());}

		// Adds an empty item for the object; the caller fills it.
		Item & Add(ObjectClass & object);

		// Gives up the object's item, if it has one, for another object to take.
		void Forget(ObjectClass const & object);

		// The item filled from the object, or NULL when the object has none.
		Item * Find(ObjectClass const & object);
		Item const * Find(ObjectClass const & object) const;

	private:
		std::vector<Item> Items;
		// The places in Items that no object holds.
		std::vector<int> Free;
};

struct RenderScene
{
	RenderItemList<TerrainRenderItem> Terrain;
	RenderItemList<AnimRenderItem> Anim;
	RenderItemList<InfantryRenderItem> Infantry;
};

// True while the scene is filled: with [Video] RenderItems=yes or while the render item check is on, outside the
// map editor.
bool RenderScene_Is_Used(void);

// True while the draws of the converted kinds read their items.
bool RenderScene_Draws_Items(void);

// Fills the scene from the game objects. Call at the end of a game frame, after the frame's orders have run.
void RenderScene_Fill(void);

// Call when a game frame starts: a draw that comes before the frame's fill then fills the scene first.
void RenderScene_Invalidate(void);

// Drops every item. Call when the game objects are replaced, as a new scenario and a load do.
void RenderScene_Reset(void);

// Call when an object is destroyed: its item is given up.
void RenderScene_Forget(ObjectClass const & object);

// Call when the light or the drawer of a map cell has changed: the next fill fills every item again, since
// the items hold the light and the drawer of their object's cell.
void RenderScene_Cells_Relit(void);

// Call when a cell's tile, height, ramp, tunnel or bridge state changes: the soldiers' depth adjustments, which read
// the cells around them, are worked out again.
void RenderScene_Terrain_Changed(void);

// Counts the calls of RenderScene_Terrain_Changed.
unsigned RenderScene_Terrain_Stamp(void);

// Counts the depth adjustments a soldier's fill took from its item and the ones it worked out, for the log.
void RenderScene_Count_Z_Adjust(bool kept);

// Call before a draw of the map view, outside the draw purity scope: fills the scene when it is not the one the
// last game frame left.
void RenderScene_Prepare_Draw(void);

// The item of a terrain object, or NULL while the scene is not used or holds no item for it; the caller then draws
// from the object.
TerrainRenderItem const * RenderScene_Terrain(ObjectClass const & object);

// The same for an animation.
AnimRenderItem const * RenderScene_Anim(ObjectClass const & object);

// The same for a soldier.
InfantryRenderItem const * RenderScene_Infantry(ObjectClass const & object);

// Logs a RENDER_SCENE line: the fills made so far, the time they took, how many items they filled and how many
// they left alone, and the items the scene holds.
void RenderScene_Log(void);
