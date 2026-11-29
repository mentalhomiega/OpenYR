/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "superbarlayout.h"

#include <algorithm>

namespace {

int Cameo_Step(SuperBarLayoutType const & layout)
{
	return(std::max(layout.CameoHeight, 1));
}

int Column_Step(SuperBarLayoutType const & layout)
{
	return(SUPERBAR_CAMEO_WIDTH + std::max(layout.Interval, 0));
}

}


int Super_Bar_Rows(SuperBarLayoutType const & layout, int area_height)
{
	// The last cameo needs its own height, not a whole step, so one fewer step than rows must fit.
	int const fit = std::max(1, (area_height - SUPERBAR_CAMEO_HEIGHT) / Cameo_Step(layout) + 1);
	return(layout.Max > 0 ? std::min(layout.Max, fit) : fit);
}


int Super_Bar_Columns(SuperBarLayoutType const & layout, int area_width)
{
	int const fit = std::max(1, (area_width - layout.LeftOffset - SUPERBAR_CAMEO_WIDTH) / Column_Step(layout) + 1);
	return(layout.MaxColumns > 0 ? std::min(layout.MaxColumns, fit) : fit);
}


int Super_Bar_Column_Capacity(SuperBarLayoutType const & layout, int rows, int column)
{
	if (column < 0) {
		return(0);
	}
	return(layout.Pyramid ? std::max(rows - column, 0) : rows);
}


std::vector<SuperBarPlace> Super_Bar_Places(SuperBarLayoutType const & layout, int count, int area_width, int area_height)
{
	std::vector<SuperBarPlace> places;
	int const rows = Super_Bar_Rows(layout, area_height);
	int const columns = Super_Bar_Columns(layout, area_width);

	int placed = 0;
	for (int column = 0; column < columns && placed < count; column++) {
		int const capacity = Super_Bar_Column_Capacity(layout, rows, column);
		for (int row = 0; row < capacity && placed < count; row++) {
			places.push_back(SuperBarPlace{column, row, column * Column_Step(layout) + layout.LeftOffset, row * Cameo_Step(layout)});
			placed++;
		}
	}
	return(places);
}


int Super_Bar_Hit(std::vector<SuperBarPlace> const & places, int x, int y)
{
	for (int index = 0; index < (int)places.size(); index++) {
		SuperBarPlace const & place = places[index];
		if (x >= place.X && x < place.X + SUPERBAR_CAMEO_WIDTH && y >= place.Y && y < place.Y + SUPERBAR_CAMEO_HEIGHT) {
			return(index);
		}
	}
	return(-1);
}


void Super_Bar_Extent(std::vector<SuperBarPlace> const & places, int & width, int & height)
{
	width = 0;
	height = 0;
	for (SuperBarPlace const & place : places) {
		width = std::max(width, place.X + SUPERBAR_CAMEO_WIDTH);
		height = std::max(height, place.Y + SUPERBAR_CAMEO_HEIGHT);
	}
}
