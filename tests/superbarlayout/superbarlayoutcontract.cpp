/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins how many rows and columns the superweapon sidebar gets, how a pyramid and a rectangle fill them,
// and which cameo a point falls on.

#include "superbarlayout.h"

#include <cstdio>

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-88s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}


void Test_Rows_And_Columns(void)
{
	SuperBarLayoutType layout;
	Check(Super_Bar_Rows(layout, 480) == 10, "480 pixels hold ten cameos of 48 pixels");
	Check(Super_Bar_Rows(layout, 40) == 1 && Super_Bar_Rows(layout, 0) == 1, "a short area still holds one row");

	layout.Max = 4;
	Check(Super_Bar_Rows(layout, 480) == 4, "Max below the height's rows wins");
	layout.Max = 20;
	Check(Super_Bar_Rows(layout, 480) == 10, "Max above the height's rows is held to the height");

	layout = SuperBarLayoutType();
	Check(Super_Bar_Columns(layout, 300) == 5, "300 pixels hold five 60 pixel columns");
	layout.MaxColumns = 2;
	Check(Super_Bar_Columns(layout, 300) == 2, "MaxColumns below the width's columns wins");
	layout = SuperBarLayoutType();
	layout.Interval = 10;
	Check(Super_Bar_Columns(layout, 300) == 4, "Interval widens the column step");
	Check(Super_Bar_Columns(layout, 10) == 1, "a narrow area still holds one column");
}


void Test_Fill(void)
{
	SuperBarLayoutType layout;
	Check(Super_Bar_Column_Capacity(layout, 4, 0) == 4 && Super_Bar_Column_Capacity(layout, 4, 3) == 1 && Super_Bar_Column_Capacity(layout, 4, 4) == 0, "a pyramid loses one cameo per column");

	std::vector<SuperBarPlace> places = Super_Bar_Places(layout, 12, 1000, 192);
	Check(places.size() == 10, "a pyramid of four rows holds ten cameos");
	Check(places[4].Column == 1 && places[4].Row == 0 && places[4].X == 60 && places[4].Y == 0, "the fifth cameo opens the second column");

	layout.Pyramid = false;
	places = Super_Bar_Places(layout, 7, 1000, 192);
	Check(places.size() == 7 && places[4].Column == 1 && places[6].Row == 2, "a rectangle fills each column to the first column's count");

	layout.MaxColumns = 1;
	places = Super_Bar_Places(layout, 9, 1000, 192);
	Check(places.size() == 4, "cameos past the last allowed column have no place");

	Check(Super_Bar_Places(layout, 0, 1000, 192).empty(), "no cameos give no places");
}


void Test_Offsets_And_Hit(void)
{
	SuperBarLayoutType layout;
	layout.Pyramid = false;
	layout.LeftOffset = 5;
	std::vector<SuperBarPlace> places = Super_Bar_Places(layout, 7, 1000, 192);
	Check(places[0].X == 5 && places[4].X == 65, "LeftOffset moves every cameo right");

	layout.LeftOffset = 0;
	places = Super_Bar_Places(layout, 7, 1000, 192);
	Check(Super_Bar_Hit(places, 59, 47) == 0 && Super_Bar_Hit(places, 0, 48) == 1, "a point inside a cameo hits it");
	Check(Super_Bar_Hit(places, 60, 0) == 4, "a point past the first column hits the second");
	Check(Super_Bar_Hit(places, 60, 200) == -1 && Super_Bar_Hit(places, -1, 0) == -1, "a point outside every cameo hits nothing");

	int width = 0;
	int height = 0;
	Super_Bar_Extent(places, width, height);
	Check(width == 120 && height == 192, "the extent covers both columns and four rows");

	layout.CameoHeight = 30;
	places = Super_Bar_Places(layout, 3, 1000, 300);
	Check(places[1].Y == 30 && Super_Bar_Hit(places, 10, 40) == 0, "closer rows overlap and the earlier cameo wins");
}

}


int main(void)
{
	Test_Rows_And_Columns();
	Test_Fill();
	Test_Offsets_And_Hit();

	if (Failures != 0) {
		std::printf("%d superbarlayout check(s) failed\n", Failures);
		return(1);
	}
	std::printf("superbarlayout: all checks passed\n");
	return(0);
}
