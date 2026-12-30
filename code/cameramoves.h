/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


// Counts the camera moves of the player at this machine: scrolls, clicks on the radar and jumps to a group, a bookmark or an
// event. In a match other than a mission the number goes out as a CAMERA_MOVES event now and then, so that a spectator and a
// replay can show it. The event changes nothing in the match.

#pragma once


// Counts the moves and holds them until they are sent. Knows nothing of the game, so tests/cameramoves builds it alone.
class CameraMoveCounter
{
	public:
		enum {
			SCROLL_GAP_MS = 400,		// A scroll that goes on within this time is still the same one.
			SEND_FRAMES = 60,			// The fewest frames between two numbers sent.
			MOST_SENT = 100			// The largest number a CAMERA_MOVES event may hold.
		};

		void Jump(void) {Count++;}
		void Scroll(unsigned int now);

		// The number to send on this frame, or 0 for none. Moves past MOST_SENT are dropped.
		int Take(int frame);

	private:
		int Count = 0;
		int LastSent = 0;
		bool HasScrolled = false;
		unsigned int LastScroll = 0;
};

void Camera_Note_Jump(void);
void Camera_Note_Scroll(void);

// Queues the moves counted so far as an order of the player. Called on every frame before the orders are sent.
void Camera_Send_Moves(void);

void Camera_Moves_Reset(void);
