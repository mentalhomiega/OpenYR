/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

#include "ellipse.h"

#include <algorithm>
#include <cstdint>


std::vector<Point2D> Ellipse_Quarter(int radx, int rady)
{
	// The terms grow with the third power of the radius, so 32 bits hold them for radii up to about a thousand pixels only.
	std::vector<Point2D> curve;
	curve.push_back(Point2D(0, rady));

	/*
	 * Set up the decision variables for the flat (low slope) arcs of the
	 * ellipse that extend away from the vertical extreme points.
	 */
	std::int64_t const rady_squared = static_cast<std::int64_t>(rady) * rady;
	std::int64_t const radx_squared = static_cast<std::int64_t>(radx) * radx;
	std::int64_t product = rady * radx_squared;
	int x = 0;
	int y = rady;
	std::int64_t xterm = 0;
	std::int64_t yterm = 2 * product;
	std::int64_t decision = radx_squared / 4 - product;

	while (true) {
		decision += rady_squared + xterm;
		if (decision >= 0) {
			yterm -= 2 * radx_squared;
			decision -= yterm;
			y--;
		}
		xterm += 2 * rady_squared;
		x++;

		if (xterm >= yterm) {
			break;
		}
		curve.push_back(Point2D(x, y));
	}

	std::size_t const flat = curve.size();
	curve.push_back(Point2D(radx, 0));

	/*
	 * Set up the decision variables for the steep (high slope) arcs of the
	 * ellipse that extend away from the horizontal extreme points.
	 */
	x = radx;
	y = 0;
	yterm = 0;
	product = radx * rady_squared;
	xterm = 2 * product;
	decision = rady_squared / 4 - product;

	while (true) {
		decision += radx_squared + yterm;
		if (decision >= 0) {
			xterm -= 2 * rady_squared;
			decision -= xterm;
			x--;
		}
		yterm += 2 * radx_squared;
		y++;

		if (yterm > xterm) {
			break;
		}
		curve.push_back(Point2D(x, y));
	}

	std::reverse(curve.begin() + flat, curve.end());
	return(curve);
}
