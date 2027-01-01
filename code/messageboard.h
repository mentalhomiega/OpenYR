/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Misc/MessageColumn.cpp, GPL-3.0-only.
#pragma once

#include "point.h"

class Surface;

// The texts of a mission in the middle of the screen (MessageDisplayInCenter of Phobos). The newest lines show over a dark
// plate and go after their time, and every line is kept with the match. A click on the plate, or the ToggleMessageList
// command, opens the list of kept lines, which the mouse wheel scrolls.

// Takes a text that shows for the given number of ticks of a second's sixtieth. Returns false when the player's setting
// leaves mission texts to the messages at the top left.
bool Message_Board_Add(char const * text, int lifetime);

// Drops the lines whose time is over. Call it once in each main loop pass.
void Message_Board_Service(void);

void Message_Board_Draw(Surface & surface);

// Opens the list of kept lines, or closes it.
void Message_Board_Toggle(void);

// Closes the list after a click beside it.
void Message_Board_Close(void);

// Scrolls the open list by lines when the point is over it. Returns whether it was.
bool Message_Board_Wheel(Point2D const & point, int lines);

// Does the board cover the point, so the map must not take a click there?
bool Message_Board_Blocks_Point(Point2D const & point);

// Puts the board's mouse gadget in the screen's button list, or takes it out.
void Message_Board_Activate(bool on);

// Forgets the lines on screen for a new match.
void Message_Board_Clear(void);

// Writes the lines on screen and the number of kept lines to the log, for the autotests.
void Message_Board_Log(void);
