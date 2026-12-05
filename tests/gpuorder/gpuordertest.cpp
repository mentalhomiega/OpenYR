/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Checks the order a GPU map pass draws its blits in (Gpu_Blit_Order): it holds every blit once, it never moves a
// blit across one it touches or across a barrier, it paints the picture the given order paints, and it gathers blits
// of one state that touch nothing between them. Needs no game data.

#include "gpuorder.h"

#include <cstdio>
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


bool Touch(GpuOrderBlit const & a, GpuOrderBlit const & b)
{
	return(a.Width > 0 && b.Width > 0 && a.Height > 0 && b.Height > 0 && a.X < b.X + b.Width && b.X < a.X + a.Width && a.Y < b.Y + b.Height && b.Y < a.Y + a.Height);
}


// Paints each blit's number over its rectangle, in the order given; a barrier paints the whole picture.
std::vector<int> Paint(std::vector<GpuOrderBlit> const & blits, std::vector<int> const & order, int width, int height)
{
	std::vector<int> picture((std::size_t)width * height, -1);
	for (int index : order) {
		GpuOrderBlit const & blit = blits[index];
		int const left = blit.Barrier ? 0 : blit.X;
		int const top = blit.Barrier ? 0 : blit.Y;
		int const right = blit.Barrier ? width : blit.X + blit.Width;
		int const bottom = blit.Barrier ? height : blit.Y + blit.Height;
		for (int y = top; y < bottom; y++) {
			for (int x = left; x < right; x++) {
				picture[(std::size_t)y * width + x] = index;
			}
		}
	}
	return(picture);
}


int Runs_Of_State(std::vector<GpuOrderBlit> const & blits, std::vector<int> const & order)
{
	int runs = 0;
	for (std::size_t i = 0; i < order.size(); i++) {
		runs += (i == 0 || blits[order[i]].State != blits[order[i - 1]].State) ? 1 : 0;
	}
	return(runs);
}

}	// namespace


int main(void)
{
	bool whole = true;
	bool kept = true;
	bool same = true;
	int moved = 0;
	for (unsigned int seed = 1; seed <= 200; seed++) {
		Seed = seed * 7919u;
		int const width = 64 + Next_Random(700);
		int const height = 64 + Next_Random(500);
		std::vector<GpuOrderBlit> blits(1 + Next_Random(300));
		for (GpuOrderBlit & blit : blits) {
			blit.Width = Next_Random(8) == 0 ? 0 : 1 + Next_Random(width / 6);
			blit.Height = 1 + Next_Random(height / 6);
			blit.X = Next_Random(width - blit.Width);
			blit.Y = Next_Random(height - blit.Height);
			blit.State = (std::uint64_t)Next_Random(4);
			blit.Barrier = Next_Random(60) == 0;
		}
		std::vector<int> const order = Gpu_Blit_Order(blits, width, height);
		std::vector<int> place(blits.size(), -1);
		whole = whole && order.size() == blits.size();
		for (std::size_t i = 0; i < order.size() && whole; i++) {
			whole = order[i] >= 0 && order[i] < (int)blits.size() && place[order[i]] < 0;
			if (whole) {
				place[order[i]] = (int)i;
				moved += order[i] != (int)i ? 1 : 0;
			}
		}
		for (std::size_t later = 0; later < blits.size() && whole && kept; later++) {
			for (std::size_t earlier = 0; earlier < later && kept; earlier++) {
				if (blits[earlier].Barrier || blits[later].Barrier || Touch(blits[earlier], blits[later])) {
					kept = place[earlier] < place[later];
				}
			}
		}
		if (whole) {
			std::vector<int> given(blits.size());
			for (std::size_t i = 0; i < given.size(); i++) {
				given[i] = (int)i;
			}
			same = same && Paint(blits, given, width, height) == Paint(blits, order, width, height);
		}
	}
	Check(whole, "the order holds every blit once");
	Check(kept, "a blit stays after the blits it touches and on its side of a barrier");
	Check(same && moved > 0, "the order paints the picture the given order paints");

	{
		// Sixty objects in a row, two cells apart, each a shadow and then an image that overlaps only its own shadow.
		std::vector<GpuOrderBlit> blits;
		for (int object = 0; object < 60; object++) {
			GpuOrderBlit shadow;
			shadow.X = object * 60 + 5;
			shadow.Y = 100;
			shadow.Width = 20;
			shadow.Height = 20;
			shadow.State = 1;
			GpuOrderBlit image = shadow;
			image.Y = 90;
			image.State = 2;
			blits.push_back(shadow);
			blits.push_back(image);
		}
		std::vector<int> const order = Gpu_Blit_Order(blits, 3840, 300);
		Check(Runs_Of_State(blits, order) == 2, "shadows and images that do not touch each other's make two runs");

		blits[59].Barrier = true;
		blits[59].State = 9;
		std::vector<int> const split = Gpu_Blit_Order(blits, 3840, 300);
		bool sides = true;
		for (std::size_t i = 0; i < split.size(); i++) {
			sides = sides && (split[i] == 59) == (i == 59) && (split[i] < 59) == (i < 59);
		}
		Check(sides && Runs_Of_State(blits, split) == 5, "a barrier keeps the blits before it before it");
	}

	{
		// A stack of blits on one spot keeps its order whatever the states.
		std::vector<GpuOrderBlit> blits(40);
		for (std::size_t i = 0; i < blits.size(); i++) {
			blits[i].X = 10;
			blits[i].Y = 10;
			blits[i].Width = 5;
			blits[i].Height = 5;
			blits[i].State = i % 3;
		}
		std::vector<int> const order = Gpu_Blit_Order(blits, 640, 480);
		bool ok = true;
		for (std::size_t i = 0; i < order.size(); i++) {
			ok = ok && order[i] == (int)i;
		}
		Check(ok, "blits on one spot keep their order");
	}

	std::printf("%d failures\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
