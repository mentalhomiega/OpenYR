/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "rect.h"

class Surface;

// The message list is the same picture from one frame to the next while no message comes or goes. With the map drawn
// by the GPU, the frame surface under the list holds only the map layer key, so the printed list can stay on it: the
// key is filled in around the text, the list is not printed again, and its rows are neither copied nor compared.

// Call before the key is filled into area. Returns the part of area that holds the list as it is to be drawn and so
// keeps its pixels, or an empty rectangle. is_drawn says whether this frame draws the list.
Rect Held_Messages_Keep(Surface const & surface, Rect const & area, bool is_drawn);

// Draws the message list, or leaves it as it stands in the rectangle Held_Messages_Keep gave for this frame. keyed is
// the area filled with the key in this frame, or an empty rectangle.
void Held_Messages_Draw(Surface & surface, Rect const & keyed);

struct HeldMessagesStats
{
	// Frames the list was left in place in, and how many of them the check found another picture in.
	int Uses;
	int Differences;
};

HeldMessagesStats Held_Messages_Stats(void);

// While on, a list left in place is printed over itself, and a pixel that changes is logged as a
// "HELD MESSAGES CHECK DIFFERENCE". OPENYR_HELD_MESSAGES_CHECK=1 turns it on from the start.
void Held_Messages_Check_Set(bool on);
