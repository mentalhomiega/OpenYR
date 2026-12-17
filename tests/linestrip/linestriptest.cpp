/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Checks the line strip maths (code/linestrip.h) against the sloped branches of XSurface::Draw_Line, which
// Reference_Pixels repeats: Line_Pixel names the same pixels in the same order, and the strip's parallelogram
// holds the centres of exactly the pixels First to First + Count - 1, with no centre on an edge, so a rasteriser
// that follows the centre rule draws those pixels and no others. Needs no game data.

#include "linestrip.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <vector>

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-64s %s\n", what, condition ? "ok" : "FAILED");
	Failures += condition ? 0 : 1;
}


unsigned int Seed = 0;

int Next_Random(int below)
{
	Seed = Seed * 1103515245u + 12345u;
	return((int)((Seed >> 8) % (unsigned int)below));
}


using Pixels = std::vector<std::pair<int, int>>;


Pixels Reference_Pixels(int x0, int y0, int x1, int y1)
{
	Pixels pixels;
	int const dx = x1 - x0;
	int const step = y1 < y0 ? -1 : 1;
	int const dy = std::abs(y1 - y0);
	int const dx2 = 2 * dx;
	int const dy2 = 2 * dy;
	int x = x0;
	int y = y0;
	if (dx > dy) {
		int delta = dy2 - dx;
		for (int i = 0; i < dx; i++) {
			pixels.emplace_back(x0 + i, y);
			if (delta > 0) {
				y += step;
				delta -= dx2;
			}
			delta += dy2;
		}
	} else {
		int delta = dx2 - dy;
		for (int i = 0; i < dy; i++) {
			pixels.emplace_back(x, y);
			if (delta > 0) {
				x++;
				delta -= dy2;
			}
			delta += dx2;
			y += step;
		}
	}
	return(pixels);
}


// Which side of the edge from corner a to corner b the centre of pixel x, y lies on; 0 means on the edge.
int Side(int const a[2], int const b[2], int x, int y)
{
	std::int64_t const px = 256 * (std::int64_t)x + 128;
	std::int64_t const py = 256 * (std::int64_t)y + 128;
	std::int64_t const cross = ((std::int64_t)b[0] - a[0]) * (py - a[1]) - ((std::int64_t)b[1] - a[1]) * (px - a[0]);
	return(cross > 0 ? 1 : (cross < 0 ? -1 : 0));
}


// The pixels whose centres the strip's parallelogram holds, among those within margin of the line's box.
// Sets on_edge when a centre lies on an edge.
Pixels Covered_Pixels(LineStrip const & strip, int x0, int y0, int x1, int y1, bool & on_edge)
{
	Pixels pixels;
	int const margin = 20;
	int const top = (y0 < y1 ? y0 : y1) - margin;
	int const bottom = (y0 < y1 ? y1 : y0) + margin;
	for (int y = top; y <= bottom; y++) {
		for (int x = x0 - margin; x <= x1 + margin; x++) {
			int positive = 0;
			int negative = 0;
			for (int i = 0; i < 4; i++) {
				int const side = Side(strip.Corner[i], strip.Corner[(i + 1) % 4], x, y);
				positive += side > 0;
				negative += side < 0;
			}
			if (positive == 4 || negative == 4) {
				pixels.emplace_back(x, y);
			} else if (positive == 0 || negative == 0) {
				on_edge = true;
			}
		}
	}
	return(pixels);
}


bool Same_Set(Pixels a, Pixels b)
{
	auto const less = [](std::pair<int, int> const & l, std::pair<int, int> const & r) { return(l < r); };
	std::sort(a.begin(), a.end(), less);
	std::sort(b.begin(), b.end(), less);
	return(a == b);
}


// Checks one line; counts the pixels the strips leave out in missed.
bool Line_Is_Right(int x0, int y0, int x1, int y1, bool whole_box, long long & missed)
{
	Pixels const reference = Reference_Pixels(x0, y0, x1, y1);
	if ((int)reference.size() != Line_Pixel_Count(x0, y0, x1, y1)) {
		return(false);
	}
	for (int i = 0; i < (int)reference.size(); i++) {
		int x, y;
		Line_Pixel(x0, y0, x1, y1, i, x, y);
		if (reference[i] != std::make_pair(x, y)) {
			return(false);
		}
	}
	LineStrip strip;
	if (!Line_Strip(x0, y0, x1, y1, strip)) {
		missed += (long long)reference.size();
		return(true);
	}
	if (strip.First < 0 || strip.Count <= 0 || strip.First + strip.Count > (int)reference.size()) {
		return(false);
	}
	missed += (long long)reference.size() - strip.Count;
	if (!whole_box) {
		// The corners lie on the edge lines, and each pixel of the run lies strictly inside.
		for (int i = strip.First; i < strip.First + strip.Count; i++) {
			int first = 0;
			for (int edge = 0; edge < 4; edge++) {
				int const side = Side(strip.Corner[edge], strip.Corner[(edge + 1) % 4], reference[i].first, reference[i].second);
				if (side == 0 || (edge > 0 && side != first)) {
					return(false);
				}
				first = side;
			}
		}
		return(true);
	}
	bool on_edge = false;
	Pixels const covered = Covered_Pixels(strip, x0, y0, x1, y1, on_edge);
	return(!on_edge && Same_Set(covered, Pixels(reference.begin() + strip.First, reference.begin() + strip.First + strip.Count)));
}

}


int main()
{
	long long missed = 0;
	long long plotted = 0;

	bool small_right = true;
	for (int dx = 1; dx <= 40 && small_right; dx++) {
		for (int dy = -40; dy <= 40 && small_right; dy++) {
			if (dy != 0) {
				small_right = Line_Is_Right(7, -3, 7 + dx, -3 + dy, true, missed);
				plotted += Line_Pixel_Count(7, -3, 7 + dx, -3 + dy);
			}
		}
	}
	Check(small_right, "every line up to 40 pixels each way");

	bool random_right = true;
	for (int i = 0; i < 150 && random_right; i++) {
		int const x0 = Next_Random(4000);
		int const y0 = Next_Random(2200);
		int const x1 = x0 + 1 + Next_Random(300);
		int y1 = y0 + Next_Random(601) - 300;
		if (y1 == y0) {
			y1++;
		}
		random_right = Line_Is_Right(x0, y0, x1, y1, true, missed);
		plotted += Line_Pixel_Count(x0, y0, x1, y1);
	}
	Check(random_right, "150 random lines up to 300 pixels");

	bool long_right = true;
	for (int i = 0; i < 20000 && long_right; i++) {
		int const x0 = Next_Random(100);
		int const y0 = Next_Random(4320);
		int const x1 = x0 + 1 + Next_Random(7680);
		int y1 = Next_Random(4320);
		if (y1 == y0) {
			y1++;
		}
		long_right = Line_Is_Right(x0, y0, x1, y1, false, missed);
		plotted += Line_Pixel_Count(x0, y0, x1, y1);
	}
	Check(long_right, "20000 random lines up to 7680 pixels");

	bool const halves = Line_Is_Right(0, 0, 2560, 1280, true, missed) && Line_Is_Right(0, 1280, 2560, 0, true, missed)
		&& Line_Is_Right(0, 0, 512, 512, true, missed) && Line_Is_Right(0, 512, 256, 0, true, missed) && Line_Is_Right(0, 0, 256, 1, true, missed);
	Check(halves, "lines whose steps fall on half pixels");

	std::printf("pixels outside the strips: %lld of %lld\n", missed, plotted);
	Check(missed * 50 < plotted, "the strips leave out under 2% of the pixels");

	std::printf("%s\n", Failures == 0 ? "ALL CHECKS PASSED" : "SOME CHECKS FAILED");
	return(Failures == 0 ? 0 : 1);
}
