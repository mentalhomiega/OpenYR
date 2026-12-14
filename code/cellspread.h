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
#include <cstdlib>
#include <map>
#include <vector>


/*
 * The cells a blast of each radius reaches, nearest first, in the order of gamemd's CellSpreadTable
 * (0xABD490). For r above 0, ring r is the entries from Count(r - 1) up to Count(r). Rings 0 to 10 follow the
 * distance rule, the longer offset plus half the shorter one, rounded down. Ring 11 does not: it
 * swaps (+-2, +-10) and (+-3, +-10) for (+-2, +-11), (-3, -11), (-3, 11) and (3, 11), and (-3, 11)
 * is listed twice.
 */

// The largest radius the table covers.
static int const CELL_SPREAD_MAX = 11;

namespace CellSpread
{
	struct Offset {
		signed char X;
		signed char Y;
	};

	// The offsets from the blast's cell, indexed below Count(CELL_SPREAD_MAX).
	inline constexpr Offset Table[] = {
		{0, 0}, {1, -1}, {0, -1}, {-1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {0, 1}, {1, 1},
		{-1, -2}, {0, -2}, {1, -2}, {-2, -1}, {2, -1}, {-2, 0}, {2, 0}, {-2, 1}, {2, 1},
		{-1, 2}, {0, 2}, {1, 2}, {-1, -3}, {0, -3}, {1, -3}, {-2, -2}, {2, -2}, {-3, -1},
		{3, -1}, {-3, 0}, {3, 0}, {-3, 1}, {3, 1}, {-2, 2}, {2, 2}, {-1, 3}, {0, 3},
		{1, 3}, {-1, -4}, {0, -4}, {1, -4}, {-3, -3}, {-2, -3}, {2, -3}, {3, -3}, {-3, -2},
		{3, -2}, {-4, -1}, {4, -1}, {-4, 0}, {4, 0}, {-4, 1}, {4, 1}, {-3, 2}, {3, 2},
		{-3, 3}, {-2, 3}, {2, 3}, {3, 3}, {-1, 4}, {0, 4}, {1, 4}, {-1, -5}, {0, -5},
		{1, -5}, {-3, -4}, {-2, -4}, {2, -4}, {3, -4}, {-4, -3}, {4, -3}, {-4, -2}, {4, -2},
		{-5, -1}, {5, -1}, {-5, 0}, {5, 0}, {-5, 1}, {5, 1}, {-4, 2}, {4, 2}, {-4, 3},
		{4, 3}, {-3, 4}, {-2, 4}, {2, 4}, {3, 4}, {-1, 5}, {0, 5}, {1, 5}, {-1, -6},
		{0, -6}, {1, -6}, {-3, -5}, {-2, -5}, {2, -5}, {3, -5}, {-4, -4}, {4, -4}, {-5, -3},
		{5, -3}, {-5, -2}, {5, -2}, {-6, -1}, {6, -1}, {-6, 0}, {6, 0}, {-6, 1}, {6, 1},
		{-5, 2}, {5, 2}, {-5, 3}, {5, 3}, {-4, 4}, {4, 4}, {-3, 5}, {-2, 5}, {2, 5},
		{3, 5}, {-1, 6}, {0, 6}, {1, 6}, {-1, -7}, {0, -7}, {1, -7}, {-3, -6}, {-2, -6},
		{2, -6}, {3, -6}, {-5, -5}, {-4, -5}, {4, -5}, {5, -5}, {-5, -4}, {5, -4}, {-6, -3},
		{6, -3}, {-6, -2}, {6, -2}, {-7, -1}, {7, -1}, {-7, 0}, {7, 0}, {-7, 1}, {7, 1},
		{-6, 2}, {6, 2}, {-6, 3}, {6, 3}, {-5, 4}, {5, 4}, {-5, 5}, {-4, 5}, {4, 5},
		{5, 5}, {-3, 6}, {-2, 6}, {2, 6}, {3, 6}, {-1, 7}, {0, 7}, {1, 7}, {-1, -8},
		{0, -8}, {1, -8}, {-3, -7}, {-2, -7}, {2, -7}, {3, -7}, {-5, -6}, {-4, -6}, {4, -6},
		{5, -6}, {-6, -5}, {6, -5}, {-6, -4}, {6, -4}, {-7, -3}, {7, -3}, {-7, -2}, {7, -2},
		{-8, -1}, {8, -1}, {-8, 0}, {8, 0}, {-8, 1}, {8, 1}, {-7, 2}, {7, 2}, {-7, 3},
		{7, 3}, {-6, 4}, {6, 4}, {-6, 5}, {6, 5}, {-5, 6}, {-4, 6}, {4, 6}, {5, 6},
		{-3, 7}, {-2, 7}, {2, 7}, {3, 7}, {-1, 8}, {0, 8}, {1, 8}, {-1, -9}, {0, -9},
		{1, -9}, {-3, -8}, {-2, -8}, {2, -8}, {3, -8}, {-5, -7}, {-4, -7}, {4, -7}, {5, -7},
		{-6, -6}, {6, -6}, {-7, -5}, {7, -5}, {-7, -4}, {7, -4}, {-8, -3}, {8, -3}, {-8, -2},
		{8, -2}, {-9, -1}, {9, -1}, {-9, 0}, {9, 0}, {-9, 1}, {9, 1}, {-8, 2}, {8, 2},
		{-8, 3}, {8, 3}, {-7, 4}, {7, 4}, {-7, 5}, {7, 5}, {-6, 6}, {6, 6}, {-5, 7},
		{-4, 7}, {4, 7}, {5, 7}, {-3, 8}, {-2, 8}, {2, 8}, {3, 8}, {-1, 9}, {0, 9},
		{1, 9}, {-1, -10}, {0, -10}, {1, -10}, {-3, -9}, {-2, -9}, {2, -9}, {3, -9}, {-5, -8},
		{-4, -8}, {4, -8}, {5, -8}, {-7, -7}, {-6, -7}, {6, -7}, {7, -7}, {-7, -6}, {7, -6},
		{-8, -5}, {8, -5}, {-8, -4}, {8, -4}, {-9, -3}, {9, -3}, {-9, -2}, {9, -2}, {-10, -1},
		{10, -1}, {-10, 0}, {10, 0}, {-10, 1}, {10, 1}, {-9, 2}, {9, 2}, {-9, 3}, {9, 3},
		{-8, 4}, {8, 4}, {-8, 5}, {8, 5}, {-7, 6}, {7, 6}, {-7, 7}, {-6, 7}, {6, 7},
		{7, 7}, {-5, 8}, {-4, 8}, {4, 8}, {5, 8}, {-3, 9}, {-2, 9}, {2, 9}, {3, 9},
		{-1, 10}, {0, 10}, {1, 10}, {0, 11}, {0, -11}, {-1, 11}, {1, 11}, {-1, -11}, {1, -11},
		{-2, 11}, {2, 11}, {-2, -11}, {2, -11}, {-3, 11}, {3, 11}, {-3, -11}, {-3, 11}, {-4, 9},
		{4, 9}, {-4, -9}, {4, -9}, {-5, 9}, {5, 9}, {-5, -9}, {5, -9}, {-6, 8}, {6, 8},
		{-6, -8}, {6, -8}, {-7, 8}, {7, 8}, {-7, -8}, {7, -8}, {-8, 7}, {8, 7}, {-8, -7},
		{8, -7}, {-8, 6}, {8, 6}, {-8, -6}, {8, -6}, {-9, 5}, {9, 5}, {-9, -5}, {9, -5},
		{-9, 4}, {9, 4}, {-9, -4}, {9, -4}, {-10, 3}, {10, 3}, {-10, -3}, {10, -3}, {-10, 2},
		{10, 2}, {-10, -2}, {10, -2}, {-11, 1}, {11, 1}, {-11, -1}, {11, -1}, {11, 0}, {-11, 0}
	};

	// The number of table entries that lie within the radius, which is limited to 0 through CELL_SPREAD_MAX.
	inline int Count(int radius)
	{
		static int const counts[CELL_SPREAD_MAX + 1] = {1, 9, 21, 37, 61, 89, 121, 161, 205, 253, 309, 369};
		return(counts[std::clamp(radius, 0, CELL_SPREAD_MAX)]);
	}

	// The radius, in whole cells, that a warhead's CellSpread reaches: the spread rounded up, except
	// that a fraction of about 0.01 over a whole number does not reach the next cell. The result is
	// held between 0 and CELL_SPREAD_MAX.
	inline int Radius_For(float cell_spread)
	{
		return(std::clamp((int)(cell_spread + 0.99f), 0, CELL_SPREAD_MAX));
	}

	struct Extra {
		int X;
		int Y;
	};

	// The longer offset plus half the shorter one, rounded down: the distance rule of the table's rings 0 to 10.
	inline int Octagonal_Distance(int x, int y)
	{
		int const ax = std::abs(x);
		int const ay = std::abs(y);
		return(std::max(ax, ay) + std::min(ax, ay) / 2);
	}

	// Whether the table lists the offset, at any radius.
	inline bool Is_Table_Cell(int x, int y)
	{
		int const size = 2 * CELL_SPREAD_MAX + 1;
		static std::vector<bool> const listed = [size]() {
			std::vector<bool> made((size_t)size * size, false);
			for (int index = 0; index < Count(CELL_SPREAD_MAX); index++) {
				made[(size_t)(Table[index].Y + CELL_SPREAD_MAX) * size + (Table[index].X + CELL_SPREAD_MAX)] = true;
			}
			return(made);
		}();
		return(std::abs(x) <= CELL_SPREAD_MAX && std::abs(y) <= CELL_SPREAD_MAX && listed[(size_t)(y + CELL_SPREAD_MAX) * size + (x + CELL_SPREAD_MAX)]);
	}

	// Whether Cells_Beyond_Table lists the offset for the radius.
	inline bool Is_Beyond_Table(int x, int y, int radius)
	{
		return(Octagonal_Distance(x, y) <= radius && !Is_Table_Cell(x, y));
	}

	// Puts offsets that are in order of rows, and of columns within a row, in the order of Cells_Beyond_Table:
	// nearest first, and those of one distance as they were.
	inline void Sort_Nearest_First(std::vector<Extra> & offsets)
	{
		std::stable_sort(offsets.begin(), offsets.end(), [](Extra const & a, Extra const & b) {
			return(Octagonal_Distance(a.X, a.Y) < Octagonal_Distance(b.X, b.Y));
		});
	}

	// The cells within radius of a blast that the table does not list, nearest first, for a radius above
	// CELL_SPREAD_MAX. Each cell appears once and none is a table entry. The list of a radius is made on the first
	// call and kept, so only one thread may call this.
	inline std::vector<Extra> const & Cells_Beyond_Table(int radius)
	{
		static std::map<int, std::vector<Extra>> kept;
		std::map<int, std::vector<Extra>>::const_iterator const found = kept.find(radius);
		if (found != kept.end()) {
			return(found->second);
		}
		std::vector<Extra> & extra = kept[radius];
		if (radius <= CELL_SPREAD_MAX) {
			return(extra);
		}
		for (int y = -radius; y <= radius; y++) {
			for (int x = -radius; x <= radius; x++) {
				if (Is_Beyond_Table(x, y, radius)) {
					extra.push_back({x, y});
				}
			}
		}
		Sort_Nearest_First(extra);
		return(extra);
	}
}
