/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The match options of the session as the room screen's options window has them.

#pragma once

#include "ui/screens/room/uiroom.h"


// Fills the options, their limits and their defaults. The least credits and the step of their slider are the lobby's own.
void UI_Room_Read_Session(UIRoomSetup & setup, int credits_min, int credits_step);

// Writes the options into Session.Options, and the tech level into BuildLevel. Spectators and added seats are not among them.
void UI_Room_Write_Session(UIRoomOptions const & options);
