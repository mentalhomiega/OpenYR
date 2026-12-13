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
#include <cmath>


namespace NativePaint {

struct Colour {
	int Red = 0;
	int Green = 0;
	int Blue = 0;
};

constexpr Colour Hex_Colour(unsigned rgb)
{
	return(Colour{(int)((rgb >> 16) & 255), (int)((rgb >> 8) & 255), (int)(rgb & 255)});
}

// The colour part of the way, from 0 to 1, from the first to the second.
inline Colour Mix(Colour const & first, Colour const & second, float second_share)
{
	float const share = std::clamp(second_share, 0.0f, 1.0f);
	return(Colour{(int)std::lround(first.Red + (second.Red - first.Red) * share), (int)std::lround(first.Green + (second.Green - first.Green) * share),
		(int)std::lround(first.Blue + (second.Blue - first.Blue) * share)});
}

}
