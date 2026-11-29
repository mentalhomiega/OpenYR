/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "gpuorder.h"

#include <algorithm>

namespace {

// The area is laid out in CELLS by CELLS cells, and each cell keeps the last run a blit touching it joined, so two
// blits in one cell count as touching.
constexpr int CELLS = 128;

struct Run
{
	std::uint64_t State = 0;
	bool Barrier = false;
	int Count = 0;
};

// The runs of one state, in the order they were started.
struct StateRuns
{
	std::uint64_t State = 0;
	std::vector<int> Runs;
};

}	// namespace


/// <summary>
/// Sorts the blits of a pass into runs of one state without moving a blit across one it touches.
/// </summary>
std::vector<int> Gpu_Blit_Order(std::vector<GpuOrderBlit> const & blits, int width, int height)
{
	int const cell = std::max(1, (std::max(width, height) + CELLS - 1) / CELLS);
	std::vector<int> last_run((std::size_t)CELLS * CELLS, -1);
	std::vector<Run> runs;
	std::vector<StateRuns> states;
	std::vector<int> run_of(blits.size(), 0);
	int last_barrier = -1;
	for (std::size_t i = 0; i < blits.size(); i++) {
		GpuOrderBlit const & blit = blits[i];
		bool const empty = blit.Width <= 0 || blit.Height <= 0;
		int const first_column = std::clamp(blit.X / cell, 0, CELLS - 1);
		int const last_column = std::clamp((blit.X + blit.Width - 1) / cell, first_column, CELLS - 1);
		int const first_row = std::clamp(blit.Y / cell, 0, CELLS - 1);
		int const last_row = std::clamp((blit.Y + blit.Height - 1) / cell, first_row, CELLS - 1);

		// The last run that holds a blit this one touches; the blit joins the earliest run of its state from there on.
		int touched = blit.Barrier ? (int)runs.size() - 1 : last_barrier;
		for (int row = first_row; row <= last_row && !empty && !blit.Barrier; row++) {
			for (int column = first_column; column <= last_column; column++) {
				touched = std::max(touched, last_run[(std::size_t)row * CELLS + column]);
			}
		}
		int place = -1;
		if (!blit.Barrier) {
			auto const found = std::find_if(states.begin(), states.end(), [&blit](StateRuns const & state) { return(state.State == blit.State); });
			if (found != states.end()) {
				int const from = (touched >= 0 && !runs[touched].Barrier && runs[touched].State == blit.State) ? touched : touched + 1;
				auto const run = std::lower_bound(found->Runs.begin(), found->Runs.end(), from);
				place = run != found->Runs.end() ? *run : -1;
			}
		}
		if (place < 0) {
			place = (int)runs.size();
			runs.push_back(Run{ blit.State, blit.Barrier, 0 });
			if (blit.Barrier) {
				last_barrier = place;
			} else {
				auto found = std::find_if(states.begin(), states.end(), [&blit](StateRuns const & state) { return(state.State == blit.State); });
				if (found == states.end()) {
					states.push_back(StateRuns{ blit.State, {} });
					found = states.end() - 1;
				}
				found->Runs.push_back(place);
			}
		}
		for (int row = first_row; row <= last_row && !empty && !blit.Barrier; row++) {
			for (int column = first_column; column <= last_column; column++) {
				last_run[(std::size_t)row * CELLS + column] = place;
			}
		}
		runs[place].Count++;
		run_of[i] = place;
	}

	std::vector<int> first(runs.size() + 1, 0);
	for (std::size_t r = 0; r < runs.size(); r++) {
		first[r + 1] = first[r] + runs[r].Count;
	}
	std::vector<int> order(blits.size(), 0);
	for (std::size_t i = 0; i < blits.size(); i++) {
		order[first[run_of[i]]++] = (int)i;
	}
	return(order);
}
