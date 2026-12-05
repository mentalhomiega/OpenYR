/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

// Whether a Bink movie is on the screen.
bool Bink_Is_Playing(void);

// Plays a Bink 1 (.BIK) movie from the game's files with our own decoder, returning when it ends or the
// player skips it. name includes the extension. Returns false when nothing could be played.
bool Bink_Play(char const * name);
