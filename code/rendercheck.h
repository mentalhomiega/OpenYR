/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "draw.hh"
#include "object.h"
#include "point.h"
#include "rect.h"
#include "zgrad.hh"

#include <vector>

class ConvertClass;
class ShapeSet;
class Surface;

// The render item check (docs/PERF_REWORKS.md, rework C, stage 2). While the check is on, each draw of an object of
// a converted kind is made twice with nothing drawn, once from the object and once from its render item, and the
// Draw_Shape calls of the two, with their emissive strength, and the ring glows they queue are compared. A RENDER_ITEM DIFFERENCE line names each kind of object whose calls
// differ, and says whether an item filled from the object at that moment gives the object's calls: the item was
// then stale, and otherwise the item or its draw lacks a value.

// True while the check is on: with OPENYR_RENDER_ITEM_CHECK=1 in the environment, or after RenderCheck_Set, which
// the renderitemcheck autotest step calls.
bool RenderCheck_Is_On(void);

// Turning the check off logs how many compared draws differed.
void RenderCheck_Set(bool enabled);

// The arguments of one Draw_Shape call.
struct RenderCheckCall
{
	Surface const * Target;
	ConvertClass const * Convert;
	ShapeSet const * Shape;
	int Frame;
	Point2D Point;
	Rect Window;
	ShapeFlags_Type Flags;
	unsigned char const * Remap;
	int HeightOffset;
	ZGradientType ZGradient;
	int Intensity;
	ShapeSet const * ZShape;
	int ZFrame;
	Point2D ZOffset;
	// The strength the call writes into the emissive mask (emissive.h).
	int Emissive;
	// A glow queued by Ring_Glow_Add and not a Draw_Shape call: Point holds its centre, Frame the frames
	// played, Intensity the frames it lasts, HeightOffset its depth and Window its clip rectangle.
	bool IsRingGlow;
};

using RenderCheckCalls = std::vector<RenderCheckCall>;

// True while a compare gathers calls: Draw_Shape and Ring_Glow_Add then hand their arguments to RenderCheck_Capture
// or RenderCheck_Capture_Ring_Glow and draw nothing.
extern bool RenderCheck_Capturing;
void RenderCheck_Capture(RenderCheckCall const & call);
void RenderCheck_Capture_Ring_Glow(Point2D const & center, int elapsed, int duration, int depth, Rect const & cliprect);

// Gathers the Draw_Shape calls made until the scope ends into the list, which it empties first.
class RenderCheckCapture
{
	public:
		explicit RenderCheckCapture(RenderCheckCalls & calls);
		~RenderCheckCapture(void);

		RenderCheckCapture(RenderCheckCapture const &) = delete;
		RenderCheckCapture & operator=(RenderCheckCapture const &) = delete;
};

bool RenderCheck_Same(RenderCheckCalls const & a, RenderCheckCalls const & b);

// Counts one compared draw.
void RenderCheck_Count(ObjectClass const & object, RenderCheckCalls const & from_object, bool same);

// Logs a draw whose calls differ; fresh_same says whether an item filled at that moment gives the object's calls.
void RenderCheck_Report(char const * pass, ObjectClass const & object, RenderCheckCalls const & from_object, RenderCheckCalls const & from_item, bool fresh_same);

// Compares one step of a draw pass made from the object (from_object()) with the same step made from its render
// item (from_item(item)); fill_fresh() returns an item filled from the object as it stands. Does nothing while the
// check is off.
template <typename Item, typename FromObject, typename FromItem, typename FillFresh>
void RenderCheck_Compare(char const * pass, ObjectClass const & object, Item const & item, FromObject && from_object, FromItem && from_item, FillFresh && fill_fresh)
{
	if (!RenderCheck_Is_On()) {
		return;
	}
	static RenderCheckCalls object_calls;
	static RenderCheckCalls item_calls;
	{
		// The draw from the object clears the redraw request, which belongs to the next fill.
		bool const request = object.IsToDisplay;
		RenderCheckCapture const capture(object_calls);
		from_object();
		object.IsToDisplay = request;
	}
	{
		RenderCheckCapture const capture(item_calls);
		from_item(item);
	}
	bool const same = RenderCheck_Same(object_calls, item_calls);
	RenderCheck_Count(object, object_calls, same);
	if (same) {
		return;
	}
	static RenderCheckCalls fresh_calls;
	{
		Item const fresh = fill_fresh();
		RenderCheckCapture const capture(fresh_calls);
		from_item(fresh);
	}
	RenderCheck_Report(pass, object, object_calls, item_calls, RenderCheck_Same(object_calls, fresh_calls));
}
