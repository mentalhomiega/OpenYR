/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "debugconsole.h"

#include "vidscale.h"
#include "windowevent.hh"
#include "winstub.h"


namespace
{

// The Windows virtual-key numbers of the keys the search box answers to.
constexpr int KEY_BACKSPACE = 0x08;
constexpr int KEY_ENTER = 0x0D;
constexpr int KEY_ESCAPE = 0x1B;

}


/// <summary>
/// Takes the keys and the characters that belong to the console's search box while it has the keys, so that none reaches the game's
/// hotkeys. A mouse press outside the window ends the typing and is left for the game.
/// </summary>
bool Debug_Console_Take(WindowEvent const & event)
{
	if (!Debug_Console_Typing()) {
		return(false);
	}
	switch (event.Type) {
		case WINDOW_EVENT_KEY_DOWN:
			if (event.VirtualKey == KEY_BACKSPACE) {
				Debug_Console_Backspace();
			} else if ((event.VirtualKey == KEY_ENTER || event.VirtualKey == KEY_ESCAPE) && !event.Repeat) {
				Debug_Console_End_Typing();
			}
			return(true);

		case WINDOW_EVENT_KEY_UP:
			return(true);

		case WINDOW_EVENT_TEXT:
			Debug_Console_Type((int)event.Text);
			return(true);

		case WINDOW_EVENT_MOUSE_DOWN: {
			Point2D point(event.X, event.Y);
			if (Video_Scaling_Active()) {
				Window_Point_To_Game(point);
			}
			if (!Debug_Console_Covers(point.X, point.Y)) {
				Debug_Console_End_Typing();
			}
			return(false);
		}

		default:
			return(false);
	}
}
