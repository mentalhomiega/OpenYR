/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "renderscene.h"

#include "_tactica.h"
#include "anim.h"
#include "dbgprint.h"
#include "globals.h"
#include "goptions.h"
#include "infantry.h"
#include "monotonic.h"
#include "object.h"
#include "perfstat.h"
#include "rendercheck.h"
#include "tactical.h"
#include "terrain.h"
#include "vector.h"

#include <cstdint>
#include <type_traits>

namespace {

RenderScene Scene;


// Raised by RenderScene_Terrain_Changed.
unsigned TerrainStamp = 1;

void Drop_Items(void)
{
	Scene.Terrain.Clear();
	Scene.Anim.Clear();
	Scene.Infantry.Clear();
	TerrainStamp++;
}

// The game frame the scene was filled at the end of; a draw of that scene comes after the frame count has risen.
int FilledFrame = -1;
bool Invalid = true;

// Raised by RenderScene_Cells_Relit, and its value at the start of the last fill.
unsigned CellLight = 1;
unsigned FilledCellLight = 0;

int Fills = 0;
std::int64_t FillNanoseconds = 0;
long long ItemsFilled = 0;
long long ItemsKept = 0;
long long ZAdjustKept = 0;
long long ZAdjustWorked = 0;


bool Is_Place_In_View(Coord const & place)
{
	Point2D pixel;
	return(TacticalMap == NULL || TacticalMap->Coord_To_Pixel(place, pixel));
}


// Whether an object that is filled in every frame is left with its place alone, since no draw of the view reads more.
template <typename Object, typename Item>
bool Fill_Place_Only(Object const & object, Item & item)
{
	if (object.IsInLimbo || RenderCheck_Is_On()) {
		return(false);
	}
	item.Place = object.Render_Coord();
	return(!Is_Place_In_View(item.Place));
}


// The item for a draw, with the rest of the values filled when the view has moved over the object since the fill.
template <typename Object, typename Item>
Item const * Item_To_Draw(ObjectClass const & object, RenderItemList<Item> & items)
{
	Item * const item = items.Find(object);
	if (item != NULL && item->IsPlaceOnly && Is_Place_In_View(item->Place)) {
		item->IsPlaceOnly = false;
		static_cast<Object const &>(object).Fill_Render(*item);
	}
	return(item);
}


// Fills the items of the objects whose draws read a changed value, or of every object, and gives a new object
// its item.
template <typename Objects, typename Item>
void Fill_Kind(Objects const & objects, RenderItemList<Item> & items, bool every)
{
	for (int index = 0; index < objects.Count(); index++) {
		auto & object = *objects[index];
		if (object.Class == NULL) {
			continue;
		}
		Item * item = items.Find(object);
		if (item == NULL) {
			item = &items.Add(object);
			object.IsRenderChanged = true;
		}
		if (every || object.Needs_Render_Fill() || object.IsToDisplay) {
			item->IsToDisplay = object.IsToDisplay;
			object.IsToDisplay = false;
			object.IsRenderChanged = false;
			if constexpr (!std::is_same_v<Item, TerrainRenderItem>) {
				item->IsPlaceOnly = Fill_Place_Only(object, *item);
			}
			if (!item->IsPlaceOnly) {
				object.Fill_Render(*item);
			}
			ItemsFilled++;
		} else {
			item->IsToDisplay = false;
			ItemsKept++;
		}
	}
}

}


template <typename Item>
void RenderItemList<Item>::Clear(void)
{
	Items.clear();
	Free.clear();
}


template <typename Item>
Item & RenderItemList<Item>::Add(ObjectClass & object)
{
	if (Free.empty()) {
		object.RenderItem = (int)Items.size();
		Items.emplace_back();
	} else {
		object.RenderItem = Free.back();
		Free.pop_back();
	}
	Item & item = Items[object.RenderItem];
	item = Item();
	item.Owner = &object;
	return(item);
}


template <typename Item>
void RenderItemList<Item>::Forget(ObjectClass const & object)
{
	if (Item * const item = Find(object)) {
		item->Owner = NULL;
		Free.push_back(object.RenderItem);
	}
}


template <typename Item>
Item * RenderItemList<Item>::Find(ObjectClass const & object)
{
	std::size_t const index = (std::size_t)object.RenderItem;
	if (index >= Items.size() || Items[index].Owner != &object) {
		return(NULL);
	}
	return(&Items[index]);
}


template <typename Item>
Item const * RenderItemList<Item>::Find(ObjectClass const & object) const
{
	return(const_cast<RenderItemList<Item> *>(this)->Find(object));
}


template class RenderItemList<TerrainRenderItem>;
template class RenderItemList<AnimRenderItem>;
template class RenderItemList<InfantryRenderItem>;


bool RenderScene_Is_Used(void)
{
	return((Options.RenderItems || RenderCheck_Is_On()) && !Debug_Map);
}


bool RenderScene_Draws_Items(void)
{
	return(Options.RenderItems);
}


void RenderScene_Fill(void)
{
	PerfScope scene_scope(PERF_FRAME_SCENE);
	FilledFrame = Frame;
	Invalid = false;
	if (!RenderScene_Is_Used()) {
		Drop_Items();
		return;
	}
	std::int64_t const start = Monotonic_Nanoseconds();
	// Filling an item can make the drawer of its cell, which counts as a relit cell for the fill after this one.
	bool const every = CellLight != FilledCellLight;
	FilledCellLight = CellLight;
	Fill_Kind(Terrains, Scene.Terrain, every);
	Fill_Kind(Anims, Scene.Anim, every);
	Fill_Kind(Infantry, Scene.Infantry, every);
	Fills++;
	FillNanoseconds += Monotonic_Nanoseconds() - start;
}


void RenderScene_Invalidate(void)
{
	Invalid = true;
}


void RenderScene_Reset(void)
{
	Drop_Items();
	Invalid = true;
}


void RenderScene_Forget(ObjectClass const & object)
{
	// Called from the object's destructor, where its kind can no longer be asked for.
	Scene.Terrain.Forget(object);
	Scene.Anim.Forget(object);
	Scene.Infantry.Forget(object);
}


void RenderScene_Cells_Relit(void)
{
	CellLight++;
}


void RenderScene_Terrain_Changed(void)
{
	TerrainStamp++;
}


unsigned RenderScene_Terrain_Stamp(void)
{
	return(TerrainStamp);
}


void RenderScene_Count_Z_Adjust(bool kept)
{
	(kept ? ZAdjustKept : ZAdjustWorked)++;
}


void RenderScene_Prepare_Draw(void)
{
	if (Invalid || Frame != FilledFrame + 1) {
		RenderScene_Fill();
		// The draws that follow belong to the frame count as it stands.
		FilledFrame = Frame - 1;
	}
}


TerrainRenderItem const * RenderScene_Terrain(ObjectClass const & object)
{
	return(Scene.Terrain.Find(object));
}


AnimRenderItem const * RenderScene_Anim(ObjectClass const & object)
{
	return(Item_To_Draw<AnimClass>(object, Scene.Anim));
}


InfantryRenderItem const * RenderScene_Infantry(ObjectClass const & object)
{
	return(Item_To_Draw<InfantryClass>(object, Scene.Infantry));
}


void RenderScene_Log(void)
{
	DebugString("RENDER_SCENE fills %d, fill time %.3f ms in all, items filled %lld, left alone %lld, terrain items %d, animation items %d, soldier items %d, soldier depth adjustments kept %lld, worked out %lld, terrain changes %u\n", Fills, (double)FillNanoseconds / 1e6, ItemsFilled, ItemsKept,
		(int)Scene.Terrain.Count(), (int)Scene.Anim.Count(), (int)Scene.Infantry.Count(), ZAdjustKept, ZAdjustWorked, TerrainStamp);
}
