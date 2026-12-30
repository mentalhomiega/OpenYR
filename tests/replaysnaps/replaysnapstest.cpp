/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins which snapshots a playing replay keeps, how it finds the one before a frame, and that a state comes back as it was packed.

#include "replaysnaps.h"

#include <cstdio>

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-76s %s\n", what, condition ? "ok" : "FAILED");
	if (!condition) {
		Failures++;
	}
}


// A state that does not pack to less than its size, so that the memory limit counts it.
SaveFileClass State(int seed, std::size_t size)
{
	SaveFileClass state;
	unsigned int value = static_cast<unsigned int>(seed) * 2654435761u + 1;
	for (std::size_t index = 0; index < size; index++) {
		value = value * 1664525u + 1013904223u;
		state.Content.push_back(static_cast<unsigned char>(value >> 24));
	}
	return(state);
}


using SnapshotsType = ReplaySnapshotsClass<int>;


void Wait_For_All(SnapshotsType const & snapshots, int last)
{
	for (int frame = 0; frame <= last; frame++) {
		if (auto const * const snapshot = snapshots.Newest_At(frame)) {
			snapshot->Image.wait();
		}
	}
}


void Check_Spacing(void)
{
	SnapshotsType snapshots;
	snapshots.Begin(3300);
	Check(snapshots.Is_Due(0) && snapshots.Newest_At(100) == nullptr, "the first frame is due and there is nothing to go back to");
	snapshots.Add(0, State(1, 100), 10);
	Check(!snapshots.Is_Due(1) && !snapshots.Is_Due(2699) && snapshots.Is_Due(2700), "the next is due a spacing later");
	snapshots.Add(2700, State(2, 100), 20);
	Check(!snapshots.Is_Due(2700) && !snapshots.Is_Due(500), "a frame played again after a jump back takes no second snapshot");
	Check(snapshots.Newest_At(2699)->Extra == 10 && snapshots.Newest_At(2700)->Extra == 20 && snapshots.Newest_At(9999)->Frame == 2700, "the newest at or before a frame is found");
	snapshots.Drop_From(2700);
	Check(snapshots.Count() == 1 && snapshots.Is_Due(2700), "a dropped snapshot is due again");
	snapshots.Drop_From(0);
	Check(snapshots.Count() == 0 && snapshots.Newest_At(0) == nullptr, "all can be dropped");

	snapshots.Begin(400000);
	Check(snapshots.Frames_Between() == 10001, "a long recording gets no more than forty");
}


void Check_State(void)
{
	SnapshotsType snapshots;
	snapshots.Begin(100);
	SaveFileClass const state = State(7, 50000);
	snapshots.Add(0, State(7, 50000), 0);
	SaveFileClass back;
	Check(back.Unpack(snapshots.Newest_At(0)->Image.get()) == SaveFileClass::RESULT_OK && back.Content == state.Content, "a state comes back as it was packed");
	int const base = snapshots.Frames_Between();
	snapshots.Add_Unfinished(base, []() {return(State(9, 60000));}, 1);
	Check(back.Unpack(snapshots.Newest_At(base)->Image.get()) == SaveFileClass::RESULT_OK && back.Content == State(9, 60000).Content, "a state finished on the packing thread comes back too");
	Check(back.Unpack(std::vector<unsigned char>()) != SaveFileClass::RESULT_OK, "a state that could not be packed is refused");
}


void Check_Memory(void)
{
	SnapshotsType snapshots(5 * 10000);
	snapshots.Begin(100000);
	int const spacing = snapshots.Frames_Between();
	for (int count = 0; count < 5; count++) {
		snapshots.Add(count * spacing, State(count, 10000), count);
		Wait_For_All(snapshots, count * spacing);
	}
	snapshots.Add(5 * spacing, State(5, 10000), 5);
	Check(snapshots.Count() == 4 && snapshots.Frames_Between() == spacing * 2, "over the limit every second one goes and the next are twice as far apart");
	Check(snapshots.Newest_At(0)->Extra == 0 && snapshots.Newest_At(spacing * 3)->Extra == 2 && snapshots.Newest_At(spacing * 5)->Extra == 5, "the first stays, and the rest cover the match evenly");
}

}


int main(void)
{
	Check_Spacing();
	Check_State();
	Check_Memory();
	std::printf(Failures == 0 ? "all passed\n" : "%d failed\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
