/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#include "cameramoves.h"

#include <algorithm>


void CameraMoveCounter::Scroll(unsigned int now)
{
	if (!HasScrolled || now - LastScroll > SCROLL_GAP_MS) {
		Count++;
	}
	HasScrolled = true;
	LastScroll = now;
}


int CameraMoveCounter::Take(int frame)
{
	if (Count == 0 || frame - LastSent < SEND_FRAMES) {
		return(0);
	}
	int const sent = std::min(Count, (int)MOST_SENT);
	Count = 0;
	LastSent = frame;
	return(sent);
}
