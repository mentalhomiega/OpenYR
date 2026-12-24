/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins which saves of a network match the machines may load together, and which files the match keeps.

#include <cstdio>
#include <vector>

#include "matchsaves.h"

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-88s %s\n", what, condition ? "ok" : "FAILED");
	if (!condition) {
		Failures++;
	}
}


// A save whose file is written and whose checksum the next frame gave.
int Saved(MatchSavesClass & saves, int frame, unsigned int checksum, bool timed = true)
{
	int const slot = saves.Add(frame, timed);
	saves.Note_Checksum(frame, checksum);
	saves.Set_Written(slot, true);
	return(slot);
}


std::vector<int> Slots(std::vector<MatchSaveType> const & saves)
{
	std::vector<int> slots;
	for (MatchSaveType const & save : saves) {
		slots.push_back(save.Slot);
	}
	return(slots);
}

}


int main(void)
{
	{
		MatchSavesClass saves;
		saves.Begin(5, {});
		Check(saves.Loadable().empty(), "a new match has no saves");
		Check(Saved(saves, 100, 0xA) == 0, "the first save takes the first number");
		Check(saves.Loadable().empty(), "a save is not offered before the players agree on its state");
		saves.Agree(99);
		Check(saves.Loadable().empty(), "agreeing on the frame before a save says nothing about it");
		saves.Agree(100);
		Check(Slots(saves.Loadable()) == std::vector<int>{0}, "a save is offered once every player had its checksum");

		Check(Saved(saves, 200, 0xB) == 1, "the next save takes the next number");
		Check(saves.Drop_Unagreed() == std::vector<int>{1}, "a split drops the save nobody agreed on");
		Check(Slots(saves.Loadable()) == std::vector<int>{0}, "a split keeps the save made before it");
		Check(saves.Add(300, true) == 1, "a dropped save gives its number back");
		saves.Agree(300);
		Check(Slots(saves.Loadable()) == std::vector<int>{0}, "a save whose file is not written is not offered");
	}

	{
		MatchSavesClass saves;
		saves.Begin(2, {});
		Saved(saves, 100, 1, false);
		for (int frame = 200; frame <= 400; frame += 100) {
			Saved(saves, frame, (unsigned)frame);
		}
		saves.Agree(400);
		Check(Slots(saves.Loadable()) == std::vector<int>({3, 2, 0}), "the newest timed saves and every player's save are offered, newest first");
		Check(saves.Find(MatchSaveIDType{200, 200}) != nullptr, "one timed save more stays for a machine a few frames ahead");
		Check(Saved(saves, 500, 500) == 1, "the save after that takes the oldest timed save's number");
		Check(saves.Find(MatchSaveIDType{200, 200}) == nullptr, "the save written over is gone");
		Check(Saved(saves, 600, 600, false) == 4, "a player's save never takes a timed save's number");
	}

	{
		MatchSavesClass saves;
		saves.Begin(1, {});
		Check(saves.Kept() == MatchSavesClass::MINIMUM_KEPT, "a match keeps at least two timed saves");
		saves.Begin(0, {});
		for (int index = 0; index < 20; index++) {
			Saved(saves, 100 + index, index);
		}
		saves.Agree(1000);
		Check(saves.Loadable().size() == 20, "a match that keeps every save numbers them on");
	}

	{
		MatchSavesClass saves;
		saves.Begin(5, {0, 2});
		Check(Slots(saves.Loadable()) == std::vector<int>({2, 0}), "a resumed match offers the files it finds");
		Check(!saves.Find(0)->ID.Is_Known() && saves.Find(MatchSaveIDType{0, 0}) == nullptr, "a file found names no state");
		Check(Saved(saves, 900, 9) == 1, "a new save takes a free number");
	}

	{
		// The master loads a save this machine, a few frames behind, has not seen agreed, and the match runs over its frames again.
		MatchSavesClass saves;
		saves.Begin(5, {});
		Saved(saves, 100, 1);
		saves.Agree_On(MatchSaveIDType{100, 2});
		Check(saves.Loadable().empty(), "a save with another checksum is another save");
		saves.Agree_On(MatchSaveIDType{100, 1});
		Check(saves.Loadable().size() == 1, "the master's word agrees on a save");
		saves.Note_Checksum(100, 7);
		Check(saves.Find(MatchSaveIDType{100, 1}) != nullptr, "an agreed save keeps its checksum when its frame runs again");
	}

	std::printf("\n%s\n", Failures == 0 ? "PASSED" : "FAILED");
	return(Failures == 0 ? 0 : 1);
}
