/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"
#include "keptground.h"

#include "_alpha.h"
#include "_rect.h"
#include "_surface.h"
#include "_zbuffer.h"
#include "abuffer.h"
#include "dbgprint.h"
#include "emissive.h"
#include "envswitch.h"
#include "ftimer.h"
#include "surface.h"
#include "zbuffer.h"

#include <algorithm>
#include <cstring>


static bool _Checked = Environment_Is_Set("OPENYR_KEPT_GROUND_CHECK");
static KeptGroundStats _Stats = {};


void KeptGroundList::Begin_Pass(Point2D const & offset, int width, int height)
{
	Pass++;
	Rect const view(0, 0, width, height);
	std::size_t pixels = 0;
	for (auto entry = Entries.begin(); entry != Entries.end();) {
		entry->Area += offset;
		pixels += entry->Colour.size();
		bool const drop = Intersect(view, entry->Area) != entry->Area || Pass - entry->LastPass > PASS_LIMIT || pixels > PIXEL_LIMIT;
		entry = drop ? Entries.erase(entry) : std::next(entry);
	}
}


void KeptGroundList::Drop_Touching(Rect const & rect)
{
	Entries.remove_if([&](KeptGround const & entry) {return(entry.Area.Is_Overlapping(rect));});
}


KeptGround & KeptGroundList::Entry_Of(Rect const & area, bool & is_new)
{
	auto const found = std::find_if(Entries.begin(), Entries.end(), [&](KeptGround const & entry) {return(entry.Area == area);});
	is_new = found == Entries.end();
	if (is_new) {
		Entries.emplace_front();
		Entries.front().Area = area;
	} else {
		Entries.splice(Entries.begin(), Entries, found);
	}
	Entries.front().LastPass = Pass;
	return(Entries.front());
}


void Kept_Ground_Check_Set(bool on)
{
	_Checked = on;
}


bool Kept_Ground_Is_Checked(void)
{
	return(_Checked);
}


KeptGroundStats Kept_Ground_Stats(void)
{
	return(_Stats);
}


// Calls row(pixels, index) for each row of area in the tile layer, where index is the place of the row in a packed copy.
template<typename Row>
static void For_Each_Tile_Row(Rect const & area, Row row)
{
	char * pixels = (char *)TileSurface->Lock(Point2D(area.X, area.Y + TacticalRect.Y));
	if (pixels == NULL) {
		return;
	}
	for (int y = 0; y < area.Height; y++) {
		row((unsigned short *)pixels, (std::size_t)y * area.Width);
		pixels += TileSurface->Stride();
	}
	TileSurface->Unlock();
}


// Whether the tile layer has emissive values in the area. The draws of the ground write none and clear those they cover.
static bool Is_Mask_Lit(Rect const & area)
{
	EmissivePlane const * const plane = Emissive_Is_Enabled() ? Emissive_Plane_For(TileSurface) : NULL;
	return(plane != NULL && Emissive_Rect_Lit(*plane, area.X, area.Y + TacticalRect.Y, area.Width, area.Height));
}


static int Depth_Bias(Rect const & area)
{
	return(DepthBuffer->Get_Scroll_Delta(area.Y));
}


void Kept_Ground_Fill(KeptGround & entry)
{
	std::size_t const pixels = (std::size_t)entry.Area.Width * entry.Area.Height;
	entry.Colour.resize(pixels);
	entry.Depth.resize(pixels);
	entry.Light.resize(pixels);
	For_Each_Tile_Row(entry.Area, [&](unsigned short const * row, std::size_t at) {
		std::memcpy(&entry.Colour[at], row, entry.Area.Width * sizeof(*row));
	});
	DepthBuffer->Copy_Out(entry.Area, entry.Depth.data());
	AlphaBuffer->Copy_Out(entry.Area, entry.Light.data());
	entry.DepthBias = Depth_Bias(entry.Area);
	entry.IsFilled = true;
}


bool Kept_Ground_Is_Current(KeptGround const & entry)
{
	return(entry.IsFilled && entry.DepthBias == Depth_Bias(entry.Area) && !Is_Mask_Lit(entry.Area)
		&& AlphaBuffer->Holds(entry.Area, entry.Light.data()));
}


void Kept_Ground_Use(KeptGround const & entry)
{
	_Stats.Uses++;
	if (!_Checked) {
		For_Each_Tile_Row(entry.Area, [&](unsigned short * row, std::size_t at) {
			std::memcpy(row, &entry.Colour[at], entry.Area.Width * sizeof(*row));
		});
		DepthBuffer->Copy_In(entry.Area, entry.Depth.data());
		return;
	}

	int rows = 0;
	For_Each_Tile_Row(entry.Area, [&](unsigned short const * row, std::size_t at) {
		rows += std::memcmp(row, &entry.Colour[at], entry.Area.Width * sizeof(*row)) != 0;
	});
	bool const depth = DepthBuffer->Holds(entry.Area, entry.Depth.data());
	if (rows != 0 || !depth) {
		_Stats.Differences++;
		DebugString("KEPT GROUND CHECK DIFFERENCE frame %d area %d,%d %dx%d: %d rows of colour, depth %s\n", Frame, entry.Area.X, entry.Area.Y, entry.Area.Width, entry.Area.Height, rows, depth ? "same" : "differs");
	}
}
