// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 OpenTS contributors

// The lobby's cue watcher: which changes of a room call for which cue.

#include "ui/uilobbysounds.h"

#include <cstdio>

namespace
{

int Failures = 0;

void Expect(bool ok, char const * what)
{
	if (!ok) {
		std::printf("FAIL: %s\n", what);
		Failures++;
	}
}

bool Is(std::vector<UILobbyCue> const & cues, std::vector<UILobbyCue> const & wanted)
{
	return(cues == wanted);
}

}


int main()
{
	UILobbyCuesClass room;
	Expect(Is(room.Changes({"Host"}, "", false), {}), "the first look is silent");
	Expect(Is(room.Changes({"Host"}, "", false), {}), "no change, no cue");
	Expect(Is(room.Changes({"Host", "Anna"}, "", false), {UILobbyCue::JOIN}), "a player joins");
	Expect(Is(room.Changes({"Host", "Anna", "Bo", "Cy"}, "", false), {UILobbyCue::JOIN, UILobbyCue::JOIN}), "two join, two cues");
	Expect(Is(room.Changes({"Host", "Bo", "Cy"}, "", false), {UILobbyCue::LEAVE}), "a player leaves");
	Expect(Is(room.Changes({"Host", "Bo", "Cy"}, "Bo: hi", false), {UILobbyCue::MESSAGE}), "a message arrives");
	Expect(Is(room.Changes({"Host", "Bo", "Cy"}, "Bo: hi", false), {}), "the same newest line is not a new message");
	Expect(Is(room.Changes({"Host", "Bo", "Cy"}, "Bo: hi", false), {}), "still none");
	Expect(Is(room.Changes({"Host", "Bo", "Cy"}, "Cy: hi", false), {UILobbyCue::MESSAGE}), "a new line from another player");
	Expect(Is(room.Changes({"Host", "Bo", "Cy"}, "", false), {}), "an emptied chat is not a message");
	Expect(Is(room.Changes({"Host", "Bo", "Cy"}, "", true), {UILobbyCue::START}), "the game is about to start");
	Expect(Is(room.Changes({"Host", "Bo", "Cy"}, "", true), {}), "the start cue plays once");

	UILobbyCuesClass busy;
	busy.Changes({"A"}, "x: 1", false);
	Expect(Is(busy.Changes({"B"}, "x: 2", false), {UILobbyCue::JOIN, UILobbyCue::LEAVE, UILobbyCue::MESSAGE}), "everything at once keeps the order");

	std::printf(Failures == 0 ? "lobbycues: all passed\n" : "lobbycues: %d failed\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
