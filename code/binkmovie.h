/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "rect.h"

#include <memory>

class Surface;

// Whether a Bink movie is on the screen.
bool Bink_Is_Playing(void);

// Plays a Bink 1 (.BIK) movie from the game's files with our own decoder, returning when it ends or the
// player skips it. name includes the extension. Returns false when nothing could be played.
bool Bink_Play(char const * name);


// A Bink movie that plays a step at a time while the game goes on, as the radar's movies do. Its sound
// plays through the engine's mixer in the Movies group.
class BinkIngameMovieClass
{
	public:
		BinkIngameMovieClass(void);
		~BinkIngameMovieClass(void);
		BinkIngameMovieClass(BinkIngameMovieClass const &) = delete;
		BinkIngameMovieClass & operator=(BinkIngameMovieClass const &) = delete;

		// Reads the movie. Returns false, with a line in the log, when it cannot be played.
		bool Open(char const * name);

		// Decodes the frames due by now; the first call starts the movie. Returns whether Draw has a new
		// picture, and sets finished once the last frame has had its time.
		bool Advance(bool & finished);

		// Draws the picture shown now over the area, scaled to fit it. Draws nothing before the first frame.
		void Draw(Surface & surface, Rect const & area) const;

		void Pause(void);
		void Resume(void);
		bool Is_Paused(void) const;
		int Width(void) const;
		int Height(void) const;

	private:
		struct StateType;
		std::unique_ptr<StateType> State;
};
