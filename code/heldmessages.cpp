/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "heldmessages.h"

#include "_rect.h"
#include "dbgprint.h"
#include "envswitch.h"
#include "ftimer.h"
#include "session.h"
#include "surface.h"
#include "video.h"

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>


namespace {

// The list is printed again after this many frames in place, whatever the key says.
constexpr int HELD_FRAMES_MOST = 120;

struct HeldMessages
{
	// What the picture was printed from (MessageListClass::Picture_Key). Empty while nothing is held.
	std::string Key;
	Rect Area;
	std::vector<unsigned short> Pixels;
	int FramesHeld = 0;
	// The pixels were left in place by the key fill of this frame.
	bool IsKept = false;
};

HeldMessages Held;
HeldMessagesStats Stats = {};
bool IsChecked = Environment_Is_Set("OPENYR_HELD_MESSAGES_CHECK");


// Passes each row of area to each as the row's pixels and its number, until one returns false. Returns whether all
// were passed.
template <typename EachRow>
bool For_Each_Row(Surface const & surface, Rect const & area, EachRow each)
{
	SurfaceLock const lock(surface);
	char const * const pixels = lock.As<char>();
	if (pixels == NULL) {
		return(false);
	}
	for (int y = 0; y < area.Height; y++) {
		if (!each((unsigned short const *)(pixels + (area.Y + y) * surface.Stride()) + area.X, y)) {
			return(false);
		}
	}
	return(true);
}


bool Is_Held_On(Surface const & surface)
{
	return(For_Each_Row(surface, Held.Area, [](unsigned short const * row, int y) {
		return(std::memcmp(row, Held.Pixels.data() + (std::size_t)y * Held.Area.Width, Held.Area.Width * sizeof(*row)) == 0);
	}));
}


bool Is_All_Key(Surface const & surface, Rect const & area)
{
	return(For_Each_Row(surface, area, [&](unsigned short const * row, int) {
		return(std::all_of(row, row + area.Width, [](unsigned short pixel) {return(pixel == VIDEO_LAYER_KEY);}));
	}));
}


std::vector<unsigned short> Copy_Of(Surface const & surface, Rect const & area)
{
	std::vector<unsigned short> copy;
	copy.reserve((std::size_t)area.Width * area.Height);
	For_Each_Row(surface, area, [&](unsigned short const * row, int) {
		copy.insert(copy.end(), row, row + area.Width);
		return(true);
	});
	return(copy);
}

}


HeldMessagesStats Held_Messages_Stats(void)
{
	return(Stats);
}


void Held_Messages_Check_Set(bool on)
{
	IsChecked = on;
}


Rect Held_Messages_Keep(Surface const & surface, Rect const & area, bool is_drawn)
{
	Held.IsKept = is_drawn && !Held.Key.empty() && ++Held.FramesHeld < HELD_FRAMES_MOST && Intersect(Held.Area, area) == Held.Area
		&& Intersect(Held.Area, surface.Get_Rect()) == Held.Area && Session.Messages.Picture_Key() == Held.Key && Is_Held_On(surface);
	if (!Held.IsKept) {
		Held.Key.clear();
		return(Rect());
	}
	return(Held.Area);
}


void Held_Messages_Draw(Surface & surface, Rect const & keyed)
{
	bool const kept = Held.IsKept && keyed.Is_Valid();
	Held.IsKept = false;
	std::string const key = Session.Messages.Picture_Key();
	if (kept && key == Held.Key && Is_Held_On(surface)) {
		Stats.Uses++;
		if (IsChecked) {
			std::vector<unsigned short> const before = Copy_Of(surface, keyed);
			Session.Messages.Draw();
			if (before != Copy_Of(surface, keyed)) {
				Stats.Differences++;
				DebugString("HELD MESSAGES CHECK DIFFERENCE frame %d\n", Frame);
			}
		}
		return;
	}

	if (kept && key != Held.Key) {
		surface.Fill_Rect(Held.Area, VIDEO_LAYER_KEY);
	}

	// Only a list over nothing but the key can be left in place, since what is drawn under it is drawn in every frame.
	Held.Key.clear();
	Rect const area = key.empty() || surface.Bytes_Per_Pixel() != sizeof(unsigned short) ? Rect() : Session.Messages.Picture_Area();
	bool const can_hold = area.Is_Valid() && Intersect(area, Intersect(keyed, surface.Get_Rect())) == area && Is_All_Key(surface, area);
	Session.Messages.Draw();
	if (can_hold) {
		Held.Key = key;
		Held.Area = area;
		Held.Pixels = Copy_Of(surface, area);
		Held.FramesHeld = 0;
	}
}
