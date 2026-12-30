/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "helperthreads.h"

#include <algorithm>
#include <atomic>
#include <thread>


enum {
	ROW_BAND_HELPERS = 3,			// The most threads that help the caller.
	ROW_BANDS_PER_THREAD = 4,		// The rows of a picture do not cost the same, so a thread takes several smaller bands.
};


/// <summary>
/// Draws the rows from 0 to rows in bands, on this thread and a few helpers, and returns once all are drawn. Waking
/// the helpers takes a moment, so this is for work of several milliseconds, such as a redraw of the whole view.
/// </summary>
/// <param name="draw">Called with the first row of a band and the row behind its last. It writes nothing outside them.</param>
template<typename Draw>
void Draw_In_Row_Bands(int rows, Draw const & draw)
{
	int const helpers = std::clamp((int)std::thread::hardware_concurrency() - 1, 0, (int)ROW_BAND_HELPERS);
	int const bands = std::clamp((helpers + 1) * ROW_BANDS_PER_THREAD, 1, std::max(rows, 1));
	std::atomic<int> next = 0;
	HelperThreadsClass::Shared().Run(helpers, [&]() {
		for (int band = next++; band < bands; band = next++) {
			draw((int)((long long)rows * band / bands), (int)((long long)rows * (band + 1) / bands));
		}
	});
}
