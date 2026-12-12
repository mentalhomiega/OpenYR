// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 OpenTS contributors

// The map picker's lists: stars and the last ten maps played.

#include "ui/uimapfavs.h"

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

}


int main()
{
	UIMapFavoritesClass lists;
	Expect(!lists.Is_Favorite("Alamo.map"), "nothing is starred at first");
	Expect(lists.Toggle_Favorite("Alamo.map"), "the first toggle stars");
	Expect(lists.Is_Favorite("ALAMO.MAP"), "a name matches without regard to case");
	Expect(!lists.Toggle_Favorite("alamo.map"), "the second toggle takes the star away");
	Expect(lists.Favorites().empty(), "the star is gone from the list");
	lists.Set_Favorite("a.map", true);
	lists.Set_Favorite("A.MAP", true);
	Expect(lists.Favorites().size() == 1, "a map is starred once");

	for (int map = 1; map <= 12; map++) {
		lists.Note_Played("m" + std::to_string(map) + ".map");
	}
	Expect(lists.Recent().size() == UIMapFavoritesClass::RECENT_MAX, "the recent list keeps ten maps");
	Expect(lists.Recent_Rank("M12.MAP") == 1, "the newest map has rank 1");
	Expect(lists.Recent_Rank("m3.map") == 10, "the tenth newest has rank 10");
	Expect(lists.Recent_Rank("m2.map") == 0, "an older map has dropped out");
	lists.Note_Played("m5.map");
	Expect(lists.Recent_Rank("m5.map") == 1 && lists.Recent().size() == 10, "playing a listed map again moves it to the front");
	Expect(lists.Recent_Rank("m12.map") == 2, "the others step back");

	UIMapFavoritesClass loaded;
	loaded.Assign(lists.Favorites(), lists.Recent());
	Expect(loaded.Recent() == lists.Recent(), "assigning the lists keeps the recent order");
	Expect(loaded.Is_Favorite("a.map"), "assigning keeps the stars");

	std::printf(Failures == 0 ? "mapfavs: all passed\n" : "mapfavs: %d failed\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
