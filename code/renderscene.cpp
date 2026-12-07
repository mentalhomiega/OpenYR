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

#include "dbgprint.h"
#include "dbgprint.h"
#include "globals.h"
#include "goptions.h"
#include "monotonic.h"
#include "object.h"
#include "perfstat.h"
#include "rendercheck.h"
#include "terrain.h"
#include "vector.h"

#include <cstdint>

namespace {

RenderScene Scene;

// The game frame the scene was filled at the end of; a draw of that scene comes after the frame count has risen.
int FilledFrame = -1;
bool Invalid = true;
int Fills = 0;
std::int64_t FillNanoseconds = 0;

}


template <typename Item>
Item & RenderItemList<Item>::Add(ObjectClass & object)
{
	object.RenderItem = (int)Items.size();
	Item & item = Items.emplace_back();
	item.Owner = &object;
	item.IsToDisplay = object.IsToDisplay;
	object.IsToDisplay = false;
	return(item);
}


template <typename Item>
Item const * RenderItemList<Item>::Find(ObjectClass const & object) const
{
	std::size_t const index = (std::size_t)object.RenderItem;
	if (index >= Items.size() || Items[index].Owner != &object) {
		return(NULL);
	}
	return(&Items[index]);
}


template class RenderItemList<TerrainRenderItem>;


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
	Scene.Terrain.Clear();
	FilledFrame = Frame;
	Invalid = false;
	if (!RenderScene_Is_Used()) {
		return;
	}
	std::int64_t const start = Monotonic_Nanoseconds();
	for (int index = 0; index < Terrains.Count(); index++) {
		TerrainClass & terrain = *Terrains[index];
		if (terrain.Class != NULL) {
			terrain.Fill_Render(Scene.Terrain.Add(terrain));
		}
	}
	Fills++;
	FillNanoseconds += Monotonic_Nanoseconds() - start;
}


void RenderScene_Invalidate(void)
{
	Scene.Terrain.Clear();
	Invalid = true;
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


void RenderScene_Log(void)
{
	DebugString("RENDER_SCENE fills %d, fill time %.3f ms in all, terrain items %d\n", Fills, (double)FillNanoseconds / 1e6, (int)Scene.Terrain.Count());
}
