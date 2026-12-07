/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "rendercheck.h"

#include "_rtti.h"
#include "dbgprint.h"
#include "globals.h"
#include "objtype.h"
#include "renderscene.h"

#include <cstdlib>
#include <map>
#include <set>
#include <string>

bool RenderCheck_Capturing = false;

namespace {

// The most RENDER_ITEM DIFFERENCE lines one run logs.
int const LOG_LIMIT = 40;

bool Enabled = false;
RenderCheckCalls * Captured = NULL;
long long Compared = 0;
long long Drawn = 0;
long long Differing = 0;
long long Stale = 0;
int LinesLogged = 0;

// What was compared for each kind of object, by RTTI.
struct KindCount
{
	long long Compared = 0;
	long long Drawn = 0;
	long long Differing = 0;
};
std::map<int, KindCount> Kinds;

// The pass and kind of object of each line already logged.
std::set<std::string> LoggedKinds;


bool Environment_Asks(void)
{
	static bool const asked = [] {
		char const * const value = std::getenv("OPENYR_RENDER_ITEM_CHECK");
		return(value != NULL && value[0] == '1');
	}();
	return(asked);
}


struct CallField
{
	char const * Name;
	long long (*Value)(RenderCheckCall const & call);
};

// In the order of Draw_Shape's parameters.
CallField const CALL_FIELDS[] = {
	{ "surface", [](RenderCheckCall const & call) {return((long long)(std::intptr_t)call.Target);} },
	{ "drawer", [](RenderCheckCall const & call) {return((long long)(std::intptr_t)call.Convert);} },
	{ "shape file", [](RenderCheckCall const & call) {return((long long)(std::intptr_t)call.Shape);} },
	{ "frame", [](RenderCheckCall const & call) {return((long long)call.Frame);} },
	{ "x", [](RenderCheckCall const & call) {return((long long)call.Point.X);} },
	{ "y", [](RenderCheckCall const & call) {return((long long)call.Point.Y);} },
	{ "window x", [](RenderCheckCall const & call) {return((long long)call.Window.X);} },
	{ "window y", [](RenderCheckCall const & call) {return((long long)call.Window.Y);} },
	{ "window width", [](RenderCheckCall const & call) {return((long long)call.Window.Width);} },
	{ "window height", [](RenderCheckCall const & call) {return((long long)call.Window.Height);} },
	{ "flags", [](RenderCheckCall const & call) {return((long long)call.Flags);} },
	{ "remap", [](RenderCheckCall const & call) {return((long long)(std::intptr_t)call.Remap);} },
	{ "depth offset", [](RenderCheckCall const & call) {return((long long)call.HeightOffset);} },
	{ "depth gradient", [](RenderCheckCall const & call) {return((long long)call.ZGradient);} },
	{ "brightness", [](RenderCheckCall const & call) {return((long long)call.Intensity);} },
	{ "depth shape file", [](RenderCheckCall const & call) {return((long long)(std::intptr_t)call.ZShape);} },
	{ "depth frame", [](RenderCheckCall const & call) {return((long long)call.ZFrame);} },
	{ "depth shape x", [](RenderCheckCall const & call) {return((long long)call.ZOffset.X);} },
	{ "depth shape y", [](RenderCheckCall const & call) {return((long long)call.ZOffset.Y);} },
	{ "emissive strength", [](RenderCheckCall const & call) {return((long long)call.Emissive);} },
	{ "ring glow", [](RenderCheckCall const & call) {return((long long)call.IsRingGlow);} },
};


// The first value in which the two calls differ, or NULL.
CallField const * First_Difference(RenderCheckCall const & a, RenderCheckCall const & b)
{
	for (CallField const & field : CALL_FIELDS) {
		if (field.Value(a) != field.Value(b)) {
			return(&field);
		}
	}
	return(NULL);
}


void Log_Summary(void)
{
	DebugString("RENDER_ITEM checked %s, draws that differed %lld, of them from a stale item %lld\n", Drawn > 0 ? "yes" : "no", Differing, Stale);
	DebugString("RENDER_SCENE compared %lld, with a draw %lld\n", Compared, Drawn);
	for (auto const & [rtti, kind] : Kinds) {
		DebugString("RENDER_SCENE kind %s compared %lld, with a draw %lld, differed %lld\n", Name_From_RTTI((RTTIType)rtti), kind.Compared, kind.Drawn, kind.Differing);
	}
	RenderScene_Log();
}

}


bool RenderCheck_Is_On(void)
{
	return(Enabled || Environment_Asks());
}


void RenderCheck_Set(bool enabled)
{
	if (Enabled && !enabled) {
		Log_Summary();
	}
	if (Enabled != enabled) {
		Compared = 0;
		Drawn = 0;
		Differing = 0;
		Stale = 0;
		LinesLogged = 0;
		LoggedKinds.clear();
		Kinds.clear();
	}
	Enabled = enabled;
	if (enabled) {
		// The items the check compares are those of a fill made with the check on.
		RenderScene_Invalidate();
	}
}


void RenderCheck_Capture(RenderCheckCall const & call)
{
	Captured->push_back(call);
}


void RenderCheck_Capture_Ring_Glow(Point2D const & center, int elapsed, int duration, int depth, Rect const & cliprect)
{
	RenderCheckCall call{};
	call.Point = center;
	call.Frame = elapsed;
	call.Intensity = duration;
	call.HeightOffset = depth;
	call.Window = cliprect;
	call.IsRingGlow = true;
	Captured->push_back(call);
}


RenderCheckCapture::RenderCheckCapture(RenderCheckCalls & calls)
{
	calls.clear();
	Captured = &calls;
	RenderCheck_Capturing = true;
}


RenderCheckCapture::~RenderCheckCapture(void)
{
	RenderCheck_Capturing = false;
	Captured = NULL;
}


bool RenderCheck_Same(RenderCheckCalls const & a, RenderCheckCalls const & b)
{
	if (a.size() != b.size()) {
		return(false);
	}
	for (std::size_t index = 0; index < a.size(); index++) {
		if (First_Difference(a[index], b[index]) != NULL) {
			return(false);
		}
	}
	return(true);
}


void RenderCheck_Count(ObjectClass const & object, RenderCheckCalls const & from_object, bool same)
{
	Compared++;
	Drawn += !from_object.empty();
	Differing += !same;
	KindCount & kind = Kinds[object.RTTI];
	kind.Compared++;
	kind.Drawn += !from_object.empty();
	kind.Differing += !same;
}


void RenderCheck_Report(char const * pass, ObjectClass const & object, RenderCheckCalls const & from_object, RenderCheckCalls const & from_item, bool fresh_same)
{
	Stale += fresh_same;
	ObjectTypeClass const * const type = object.Class_Of();
	std::string const kind = std::string(pass) + ": " + Name_From_RTTI(object.RTTI) + " " + (type != NULL ? type->Name() : "?");
	if (LinesLogged >= LOG_LIMIT || !LoggedKinds.insert(kind + (fresh_same ? " stale" : "")).second) {
		return;
	}
	LinesLogged++;
	Cell const cell = object.Get_Cell();
	char const * const cause = fresh_same ? "the item is stale" : "a fresh item differs too";
	std::size_t index = 0;
	while (index < from_object.size() && index < from_item.size() && First_Difference(from_object[index], from_item[index]) == NULL) {
		index++;
	}
	if (index < from_object.size() && index < from_item.size()) {
		CallField const & field = *First_Difference(from_object[index], from_item[index]);
		DebugString("RENDER_ITEM DIFFERENCE frame %d %s id %d at %d,%d: call %d of %d differs in %s: %lld from the object, %lld from the item; %s\n", Frame, kind.c_str(), object.Fetch_ID(), cell.X, cell.Y,
			(int)index, (int)from_object.size(), field.Name, field.Value(from_object[index]), field.Value(from_item[index]), cause);
	} else {
		DebugString("RENDER_ITEM DIFFERENCE frame %d %s id %d at %d,%d: %d calls from the object, %d from the item; %s\n", Frame, kind.c_str(), object.Fetch_ID(), cell.X, cell.Y,
			(int)from_object.size(), (int)from_item.size(), cause);
	}
}
