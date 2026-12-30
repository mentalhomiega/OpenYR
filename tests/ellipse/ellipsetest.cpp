/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins that the outline of an ellipse stays on the ellipse and has no gap, also at the radii of long range rings.

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "ellipse.h"

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-72s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}

}


int main()
{
	for (int const radius : {2, 60, 900, 1300, 2700, 12000}) {
		std::vector<Point2D> const curve = Ellipse_Quarter(radius, radius / 2);
		bool is_joined = curve.front() == Point2D(0, radius / 2) && curve.back() == Point2D(radius, 0);
		bool is_near = true;
		for (std::size_t index = 0; index < curve.size(); index++) {
			// The height of the true curve at this column, or the width at this row where the curve is steep, within two pixels.
			double const x = curve[index].X;
			double const y = curve[index].Y;
			double const height = radius / 2 * std::sqrt(std::fmax(0.0, 1.0 - x * x / radius / radius));
			double const width = radius * std::sqrt(std::fmax(0.0, 1.0 - y * y / (radius / 2) / (radius / 2)));
			is_near = is_near && (std::fabs(height - y) < 2 || std::fabs(width - x) < 2);
			if (index > 0) {
				is_joined = is_joined && std::abs(curve[index].X - curve[index - 1].X) <= 2 && std::abs(curve[index].Y - curve[index - 1].Y) <= 2;
			}
		}
		char what[80];
		std::snprintf(what, sizeof(what), "radius %d: every pixel lies on the ellipse", radius);
		Check(is_near, what);
		std::snprintf(what, sizeof(what), "radius %d: the outline has no gap", radius);
		Check(is_joined, what);
	}
	return(Failures == 0 ? 0 : 1);
}
