/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#include "always.h"

#include "cameramoves.h"

#include "event.h"
#include "globals.h"
#include "house.h"
#include "queue.h"
#include "replay.h"
#include "session.h"
#include "stimer.h"
#include "watchview.h"


namespace
{

CameraMoveCounter Moves;

}


void Camera_Note_Jump(void)
{
	Moves.Jump();
}


void Camera_Note_Scroll(void)
{
	Moves.Scroll(timeGetTime());
}


void Camera_Send_Moves(void)
{
	if (Session.Type == GAME_NORMAL || Replay_Is_Playing() || PlayerPtr == NULL || Is_Watching_Match()) {
		return;
	}
	int const moves = Moves.Take(Frame);
	if (moves > 0) {
		OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::CAMERA_MOVES, moves));
	}
}


void Camera_Moves_Reset(void)
{
	Moves = CameraMoveCounter();
}
