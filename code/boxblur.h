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
#include <vector>


// Blurs one colour of a picture held as numbers, with three passes of a box blur that reach the radius given, each way.
// The edges repeat their own pixels.
inline void Blur_Channel(std::vector<float> & values, int width, int height, int radius)
{
	std::vector<float> line(std::max(width, height));
	float const weight = 1.0f / (2 * radius + 1);

	for (int pass = 0; pass < 6; pass++) {
		bool const across = (pass % 2) == 0;
		int const length = across ? width : height;
		int const lines = across ? height : width;
		int const step = across ? 1 : width;
		int const lead = across ? width : 1;

		for (int index = 0; index < lines; index++) {
			float * first = &values[index * lead];
			for (int at = 0; at < length; at++) {
				float sum = 0;
				for (int offset = -radius; offset <= radius; offset++) {
					sum += first[std::clamp(at + offset, 0, length - 1) * step];
				}
				line[at] = sum * weight;
			}
			for (int at = 0; at < length; at++) {
				first[at * step] = line[at];
			}
		}
	}
}
