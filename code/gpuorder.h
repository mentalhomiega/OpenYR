/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <cstdint>
#include <vector>


// One blit of a map pass as Gpu_Blit_Order sees it: its rectangle in the pass's area, the state its draw needs, and
// whether it is a barrier, a blit that reads what every blit before it drew.
struct GpuOrderBlit
{
	int X = 0;
	int Y = 0;
	int Width = 0;
	int Height = 0;
	std::uint64_t State = 0;
	bool Barrier = false;

	bool operator==(GpuOrderBlit const &) const = default;
};

// The order in which to draw the blits of a pass over an area of width by height pixels so that blits of one state
// follow each other where the picture allows: the indices of blits, each once. A blit stays after every earlier blit
// whose rectangle it touches and on its side of every barrier, so drawing in this order gives the picture that
// drawing in the given order gives, as long as a blit that is no barrier reads and writes only its own rectangle.
std::vector<int> Gpu_Blit_Order(std::vector<GpuOrderBlit> const & blits, int width, int height);
