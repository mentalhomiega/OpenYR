/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <algorithm>


struct RadarNameLayoutType
{
	bool Header;		// The column titles are drawn above the rows.
	int Rows;			// Players in one column.
	int Columns;
};


/// <summary>
/// Fits the radar's player list into the height of the radar box: one column under the titles while every player has a
/// row there, else more columns, and no titles when two columns under them would not hold everybody.
/// </summary>
inline RadarNameLayoutType Radar_Name_Layout(int players, int height, int header_height, int row_height)
{
	bool header = true;
	int rows = std::max((height - header_height) / row_height, 1);
	if (players > rows * 2) {
		header = false;
		rows = std::max(height / row_height, 1);
	}
	return(RadarNameLayoutType{header, rows, std::max((players + rows - 1) / rows, 1)});
}
