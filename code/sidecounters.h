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

#include <string>

class Surface;
class TechnoClass;

// The Phobos power surplus and harvester counters beside the credits. Each is off until the player turns on
// Options.ShowSidebarCounters, which uimd.ini's PowerDelta.Show=no or HarvesterCounter.Show=no overrides, or until
// PowerDelta.Force or HarvesterCounter.Force in [Sidebar] of uimd.ini, the rules or a map's rule overrides forces it.

// Counts again and returns true when a shown counter's text or colour changed since the last call. Power is
// read on every call; the harvesters are counted twice a second. Returns false while both counters are off.
bool Sidebar_Counters_Update(void);

// Draws the counters in the credits strip of the classic sidebar: power at the left end, harvesters at the right.
void Sidebar_Counters_Draw_Strip(Surface & surface, Rect const & strip);

// Draws the counters on the modern frame, along the bottom of the radar. Does nothing outside the modern interface.
void Sidebar_Counters_Draw_Panel(Surface & surface);

// Does the object count as one of the harvesters, and is it at work now?
bool Is_Counted_Harvester(TechnoClass const & techno);
bool Is_Harvester_Busy(TechnoClass const & techno);

// What a counter shows now, for the autotests: which is 0 for power, 1 for harvesters and 2 for weeds. Returns false while
// that counter is off. The colour is one of green, yellow, red and grey, or three numbers where the side sets it.
bool Sidebar_Counter_Text(int which, std::string & text, std::string & colour);
