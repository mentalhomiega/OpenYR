/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <optional>
#include <string>
#include <vector>

/*
 * The match time of a frame, and the frame of a match time, for a match whose frames change length as the game speed or the
 * network timing does. Only a replay knows the changes ahead of the frame it plays.
 */
class MatchTimeClass
{
	public:

		// Starts a match whose frames last that many nanoseconds from frame 0 on.
		void Start(double nanoseconds);

		// From that frame on the frames last that long. Changes are added in the order of their frames.
		void Change(int frame, double nanoseconds);

		// The time in seconds that has passed when the frame begins; 0 before frame 0.
		double Seconds_At(int frame) const;

		// The first frame that begins at that time or later.
		int Frame_At(double seconds) const;

	private:

		struct SpanType
		{
			int Frame;
			double Begin;		// Nanoseconds since frame 0.
			double Length;		// Nanoseconds of one frame.
		};

		std::vector<SpanType> Spans;
};

// Reads a match time a person typed: minutes, minutes:seconds or hours:minutes:seconds. Gives the seconds, or nothing for any
// other text. Parts after a colon are below 60, and the time is below 100 hours.
std::optional<int> Parse_Match_Time(std::string const & text);
