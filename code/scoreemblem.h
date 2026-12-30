/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <vector>

// One frame of a score screen's emblem animation, three floats a pixel from 0 to 255.
struct EmblemFrame
{
	int Width;
	int Height;
	std::vector<float> Colors;
};

// How much of each pixel the stock machine and its emblem cover, and how much the row of bulbs beside them, from 0 to 1.
// Both are empty for a picture that does not show the stock machine.
struct EmblemOutline
{
	std::vector<float> Solid;
	std::vector<float> Bulbs;
};

EmblemOutline Trace_Emblem(EmblemFrame const & unlit, char side_letter);
std::vector<float> Cut_Out_Emblem(EmblemFrame const & frame, EmblemFrame const & unlit, EmblemOutline const & outline);
