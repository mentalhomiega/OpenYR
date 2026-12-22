/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "radarnames.h"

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

// Rows as the radar draws them: 9 pixels each, under titles of 11.
RadarNameLayoutType Layout(int players, int height)
{
	return(Radar_Name_Layout(players, height, 11, 9));
}


// Whether every player has a place inside the height.
bool All_Inside(int players, int height)
{
	RadarNameLayoutType const layout = Layout(players, height);
	int const used = (layout.Header ? 11 : 0) + layout.Rows * 9;
	return(used <= height && layout.Rows * layout.Columns >= players);
}

}


int main(void)
{
	// The classic radar leaves 106 pixels, the modern box 60 to 146.
	RadarNameLayoutType layout = Layout(8, 106);
	Check(layout.Header && layout.Rows == 10 && layout.Columns == 1, "eight players keep one column under the titles");
	layout = Layout(16, 106);
	Check(layout.Header && layout.Columns == 2, "sixteen players on the classic radar take two columns");
	layout = Layout(8, 60);
	Check(layout.Header && layout.Columns == 2, "eight players on a wide map take two columns");
	layout = Layout(16, 60);
	Check(!layout.Header && layout.Columns == 3, "sixteen players on a wide map drop the titles");

	bool inside = true;
	for (int height = 60; height <= 146; height++) {
		for (int players = 0; players <= 16; players++) {
			inside = inside && All_Inside(players, height);
		}
	}
	Check(inside, "every player of a match of up to 16 has a row inside every radar box");

	std::printf("%s\n", Failures == 0 ? "PASS" : "FAIL");
	return(Failures == 0 ? 0 : 1);
}
