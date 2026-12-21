/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

// The draw purity check (docs/PERF_REWORKS.md, rework C). A draw must leave the game state as it found it. While the
// check is on, a draw is framed by two snapshots of the state a save would hold, and by the sync checksum. Each saved
// value that the draw changed is logged once as a DRAW_PURE line naming the object, the source line that saves the
// value, and the value before and after.

// Checks every draw with an interval of 1, every second draw with 2 and so on; 0 turns the check off and logs how many
// checked draws changed the state. -DRAWPURECHECK=<interval> on the command line and the drawpurecheck autotest step call
// it, and OPENYR_DRAW_PURE_CHECK=<interval> in the environment turns the check on without a call.
void DrawPure_Set_Check(int interval);

// Frames one draw. Only the outermost scope checks, and only while a mission is running.
class DrawPureScope
{
	public:
		DrawPureScope(void);
		~DrawPureScope(void);

		DrawPureScope(DrawPureScope const &) = delete;
		DrawPureScope & operator=(DrawPureScope const &) = delete;

	private:
		bool Checking;
};
