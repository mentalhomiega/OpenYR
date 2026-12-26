/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins the match time of a frame and the frame of a match time, across changes of the frame rate, and the times a person types.

#include "matchtime.h"

#include <cstdio>

namespace {

int Failures = 0;

constexpr double MINUTE = 60.0;


void Check(bool condition, char const * what)
{
	std::printf("%-76s %s\n", what, condition ? "ok" : "FAILED");
	if (!condition) {
		Failures++;
	}
}


// Every second's first frame shows that second, and the frame before it the second before.
bool Agrees(MatchTimeClass const & time, int seconds)
{
	for (int second = 1; second <= seconds; second++) {
		int const frame = time.Frame_At(second);
		if ((int)time.Seconds_At(frame) != second || (int)time.Seconds_At(frame - 1) != second - 1) {
			std::printf("second %d frame %d\n", second, frame);
			return(false);
		}
	}
	return(true);
}


void Check_Rates(void)
{
	MatchTimeClass time;
	Check(time.Seconds_At(100) == 0.0 && time.Frame_At(100) == 0, "a match that never started has no time");

	time.Start(1e9 / 45);
	Check(time.Frame_At(MINUTE) == 2700 && time.Frame_At(0) == 0 && time.Frame_At(-5) == 0, "a minute at 45 frames a second is 2700 frames");
	Check(Agrees(time, 7200), "two hours at 45 frames a second");

	time.Start(1e9 / 60);
	Check(time.Frame_At(MINUTE) == 3600 && Agrees(time, 7200), "two hours at 60 frames a second");

	time.Start(1e9 / 45);
	time.Change(901, 1e9 / 30);
	Check((int)time.Seconds_At(900) == 20 && time.Frame_At(20) == 900, "a time before the change keeps the first rate");
	Check((int)(time.Seconds_At(901 + 300) - time.Seconds_At(901)) == 10, "frames after the change last as long as the new rate says");
	time.Change(2000, 1e9 / 60);
	Check(Agrees(time, 3600), "an hour with two changes of the rate");

	time.Start(1e9 / 45);
	time.Change(500, 1e9 / 30);
	time.Change(500, 1e9 / 45);
	Check(time.Frame_At(MINUTE) == 2700, "of two changes on one frame the last holds");
	time.Change(0, 1e9 / 60);
	Check(time.Frame_At(MINUTE) == 3600, "a change on frame 0 is the rate of the whole match");
}


void Check_Text(void)
{
	Check(Parse_Match_Time("12") == 720 && Parse_Match_Time("0") == 0, "a number alone is minutes");
	Check(Parse_Match_Time("12:30") == 750 && Parse_Match_Time(" 4:05 ") == 245 && Parse_Match_Time("90:00") == 5400, "minutes and seconds");
	Check(Parse_Match_Time("1:02:05") == 3725, "hours, minutes and seconds");
	for (char const * const text : {"", " ", "abc", "12:", ":30", "12:60", "1:60:00", "-5", "1:-5", "12.5", "1:2:3:4", "100:00:00", "99999999", "12 30"}) {
		Check(!Parse_Match_Time(text), text);
	}
}

}


int main(void)
{
	Check_Rates();
	Check_Text();
	std::printf(Failures == 0 ? "all passed\n" : "%d failed\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
