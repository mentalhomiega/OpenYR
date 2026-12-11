/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

// Is a reading taken every interval frames due? A frame before the last reading means a new game or a loaded save
// started over, so the reading is due at once instead of after the old game's length.
inline bool Frame_Sample_Due(int frame, int last_frame, int interval)
{
	return(frame < last_frame || frame - last_frame >= interval);
}
