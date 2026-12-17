/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "linestrip.h"

#include <cstdint>
#include <cstdlib>
#include <numeric>


namespace {

// A sloped line as the line drawer walks it: one pixel for each of Major steps along its long axis,
// stepping Minor times in all along the other.
struct Walk
{
	std::int64_t Major;
	std::int64_t Minor;
	bool Steep;
	bool Up;
};


Walk Walk_Of(int x0, int y0, int x1, int y1)
{
	std::int64_t const dx = (std::int64_t)x1 - x0;
	std::int64_t const dy = std::llabs((std::int64_t)y1 - y0);
	bool const steep = dx <= dy;
	return(Walk{ steep ? dy : dx, steep ? dx : dy, steep, y1 < y0 });
}


// The steps taken along the short axis before the pixel at index: index * Minor / Major, with a half rounded down.
std::int64_t Minor_Steps(Walk const & walk, std::int64_t index)
{
	std::int64_t const over = 2 * index * walk.Minor - walk.Major;
	return(over <= 0 ? 0 : (over + 2 * walk.Major - 1) / (2 * walk.Major));
}


std::int64_t Floor_Div(std::int64_t value, std::int64_t by)
{
	return(value >= 0 ? value / by : -((-value + by - 1) / by));
}


// The inverse of value modulo modulus, which share no factor.
std::int64_t Inverse(std::int64_t value, std::int64_t modulus)
{
	std::int64_t r0 = modulus, r1 = value % modulus;
	std::int64_t t0 = 0, t1 = 1;
	while (r1 != 0) {
		std::int64_t const quotient = r0 / r1;
		std::int64_t const r2 = r0 - quotient * r1;
		std::int64_t const t2 = t0 - quotient * t1;
		r0 = r1;
		r1 = r2;
		t0 = t1;
		t1 = t2;
	}
	return(((t0 % modulus) + modulus) % modulus);
}


bool On_Pixel_Centre(std::int64_t position)
{
	return((((position % 256) + 256) % 256) == 128);
}

}


int Line_Pixel_Count(int x0, int y0, int x1, int y1)
{
	return((int)Walk_Of(x0, y0, x1, y1).Major);
}


void Line_Pixel(int x0, int y0, int x1, int y1, int index, int & x, int & y)
{
	Walk const walk = Walk_Of(x0, y0, x1, y1);
	int const along = index;
	int const across = (int)Minor_Steps(walk, index);
	x = x0 + (walk.Steep ? across : along);
	int const down = walk.Steep ? along : across;
	y = walk.Up ? y0 - down : y0 + down;
}


bool Line_Strip(int x0, int y0, int x1, int y1, LineStrip & strip)
{
	Walk const walk = Walk_Of(x0, y0, x1, y1);

	// Along the long axis U and the short axis V, in 1/256 pixel from the first pixel's corner, the top edge is
	// V = ((U - 128) * Minor - shift) / Major. A shift between 0 and 128 times the common factor puts the centre
	// of each pixel the line plots, and no other, between that edge and the same edge 256 lower. The corners must
	// be whole, so the edge runs between the points where the division leaves nothing.
	std::int64_t const factor = std::gcd(walk.Major, walk.Minor);
	std::int64_t const period = walk.Major / factor;
	std::int64_t const slope = walk.Minor / factor;
	std::int64_t const SHIFT = 64;
	std::int64_t const first_point = 128 + (SHIFT * Inverse(slope, period)) % period;

	std::int64_t low = first_point + (Floor_Div(-256 - (first_point - 128), period) + 1) * period;
	std::int64_t high = first_point + (Floor_Div(256 * walk.Major - (first_point - 128) - 1, period)) * period;
	for (int tries = 0; tries < 256 && On_Pixel_Centre(low); tries++) {
		low += period;
	}
	for (int tries = 0; tries < 256 && On_Pixel_Centre(high); tries++) {
		high -= period;
	}
	if (On_Pixel_Centre(low) || On_Pixel_Centre(high)) {
		return(false);
	}
	strip.First = (int)(Floor_Div(low - 128, 256) + 1);
	strip.Count = (int)(Floor_Div(high - 128, 256) + 1) - strip.First;
	if (strip.Count <= 0) {
		return(false);
	}

	std::int64_t const ends[2] = { low, high };
	for (int corner = 0; corner < 4; corner++) {
		std::int64_t const along = ends[corner == 1 || corner == 2];
		std::int64_t const across = ((along - 128) * slope - SHIFT) / period + (corner >= 2 ? 256 : 0);
		std::int64_t const right = walk.Steep ? across : along;
		std::int64_t const down = walk.Steep ? along : across;
		strip.Corner[corner][0] = (int)(256 * (std::int64_t)x0 + right);
		strip.Corner[corner][1] = (int)(walk.Up ? 256 * ((std::int64_t)y0 + 1) - down : 256 * (std::int64_t)y0 + down);
	}
	return(true);
}
