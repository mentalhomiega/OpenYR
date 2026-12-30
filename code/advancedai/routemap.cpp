/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * Follows ideas of the Advanced AI by Rampastring in Vinifera (GPL-3.0-or-later).
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "advancedai/routemap.h"

#include "_map.h"
#include "cell.h"

#include <algorithm>
#include <climits>
#include <functional>
#include <map>
#include <queue>


bool RouteMapClass::Is_Inside(Cell const & cell)
{
	constexpr int EDGE = WIDE * KnowledgeClass::BLOCK_CELLS;
	return(cell.X >= 0 && cell.Y >= 0 && cell.X < EDGE && cell.Y < EDGE);
}


// The zone of a cell. Over water, only those who keep to the land go by the bridge.
static int Zone_At(Cell const & cell, MZoneType movement)
{
	return(Map.Get_Cell_Zone(cell, movement, movement == MZONE_NORMAL && Map[cell].Is_Bridge_Here()));
}


// The zone most of the open ground around a cell belongs to. The cell itself may lie under a structure or on a cliff.
static int Common_Zone(Cell const & from, MZoneType movement)
{
	constexpr int RADIUS = 8;

	std::map<int, int> count;
	for (int y = from.Y - RADIUS; y <= from.Y + RADIUS; y++) {
		for (int x = from.X - RADIUS; x <= from.X + RADIUS; x++) {
			Cell const cell(x, y);
			if (!Map.In_Local_Radar(cell)) {
				continue;
			}
			bool const is_passable = movement == MZONE_NORMAL ? Ground[Map[cell].Land_Type()].Cost[SPEED_TRACK] > 0 : MZonePassability[movement][Map[cell].Passability] == TRAVERSAL_PASSABLE;
			if (is_passable) {
				count[Zone_At(cell, movement)]++;
			}
		}
	}
	int best = -1;
	int most = 0;
	for (auto const & [zone, cells] : count) {
		if (zone >= 0 && cells > most) {
			best = zone;
			most = cells;
		}
	}
	return(best);
}


void RouteMapClass::Survey(Cell const & from, MZoneType movement)
{
	// The middle of a block first, then cells around it.
	static Cell const _spots[] = {Cell(4, 4), Cell(2, 2), Cell(6, 2), Cell(2, 6), Cell(6, 6), Cell(4, 1), Cell(1, 4), Cell(7, 4), Cell(4, 7)};

	Spots.fill(Cell(0, 0));
	Danger.fill(0);
	int const zone = Common_Zone(from, movement);
	for (int block = 0; block < WIDE * WIDE; block++) {
		for (Cell const & spot : _spots) {
			Cell const cell(block % WIDE * KnowledgeClass::BLOCK_CELLS + spot.X, block / WIDE * KnowledgeClass::BLOCK_CELLS + spot.Y);
			if (Map.In_Local_Radar(cell) && Zone_At(cell, movement) == zone) {
				Spots[block] = cell;
				break;
			}
		}
	}
}


void RouteMapClass::Add_Danger(Cell const & cell, int worth)
{
	if (!Is_Inside(cell)) {
		return;
	}
	int const x = cell.X / KnowledgeClass::BLOCK_CELLS;
	int const y = cell.Y / KnowledgeClass::BLOCK_CELLS;
	for (int row = std::max(0, y - 1); row <= std::min(WIDE - 1, y + 1); row++) {
		for (int column = std::max(0, x - 1); column <= std::min(WIDE - 1, x + 1); column++) {
			Danger[row * WIDE + column] += worth;
		}
	}
}


int RouteMapClass::Closest_Block(Cell const & cell) const
{
	constexpr int BLOCK = KnowledgeClass::BLOCK_CELLS;
	int const middle_row = std::clamp(cell.Y / BLOCK, 0, WIDE - 1);
	int const middle_column = std::clamp(cell.X / BLOCK, 0, WIDE - 1);
	int best = -1;
	int best_distance = INT_MAX;
	auto look = [&](int row, int column) {
		int const block = row * WIDE + column;
		if (column < 0 || column >= WIDE || Spots[block] == Cell(0, 0)) {
			return;
		}
		int const distance = AdvancedAIRules::Cells_Between(Spots[block], cell);
		if (distance < best_distance || (distance == best_distance && block < best)) {
			best = block;
			best_distance = distance;
		}
	};
	// Ring by ring around the cell, until every spot farther out is too far away.
	for (int ring = 0; ring < WIDE && best_distance > (ring - 1) * BLOCK; ring++) {
		for (int row = std::max(0, middle_row - ring); row <= std::min(WIDE - 1, middle_row + ring); row++) {
			bool const is_edge = row == middle_row - ring || row == middle_row + ring;
			for (int column = middle_column - ring; column <= middle_column + ring; column += is_edge ? 1 : std::max(1, 2 * ring)) {
				look(row, column);
			}
		}
	}
	return(best);
}


int RouteMapClass::Distance_From(Cell const & cell, int limit) const
{
	constexpr int BLOCK = KnowledgeClass::BLOCK_CELLS;
	int const around = limit / BLOCK + 1;
	int best = INT_MAX;
	for (int row = std::max(0, cell.Y / BLOCK - around); row <= std::min(WIDE - 1, cell.Y / BLOCK + around); row++) {
		for (int column = std::max(0, cell.X / BLOCK - around); column <= std::min(WIDE - 1, cell.X / BLOCK + around); column++) {
			Cell const & spot = Spots[row * WIDE + column];
			best = spot != Cell(0, 0) ? std::min(best, AdvancedAIRules::Cells_Between(spot, cell)) : best;
		}
	}
	return(best <= limit ? best : INT_MAX);
}


Cell RouteMapClass::Reachable_Near(Cell const & cell) const
{
	int const block = Closest_Block(cell);
	return(block >= 0 ? Spots[block] : Cell(0, 0));
}


std::vector<Cell> RouteMapClass::Way_To(Cell const & from, Cell const & target, int own_worth) const
{
	std::vector<Cell> way;
	int const start = Closest_Block(from);
	int const goal = Closest_Block(target);
	if (start < 0 || goal < 0) {
		return(way);
	}

	std::vector<int> cost(WIDE * WIDE, INT_MAX);
	std::vector<int> before(WIDE * WIDE, -1);
	using EntryType = std::pair<int, int>;
	std::priority_queue<EntryType, std::vector<EntryType>, std::greater<EntryType>> open;
	cost[goal] = 0;
	open.push({0, goal});
	// From the goal back, so that each block points to the next one on the way.
	while (!open.empty()) {
		auto const [spent, block] = open.top();
		open.pop();
		if (block == start) {
			break;
		}
		if (spent != cost[block]) {
			continue;
		}
		for (int dy = -1; dy <= 1; dy++) {
			for (int dx = -1; dx <= 1; dx++) {
				int const x = block % WIDE + dx;
				int const y = block / WIDE + dy;
				int const next = y * WIDE + x;
				if ((dx == 0 && dy == 0) || x < 0 || y < 0 || x >= WIDE || y >= WIDE || Spots[next] == Cell(0, 0)) {
					continue;
				}
				int const step = dx != 0 && dy != 0 ? 14 : 10;
				long long const danger = std::min(10LL, Danger[next] * 4LL / std::max(1, own_worth));
				int const total = spent + step * static_cast<int>(1 + danger);
				if (total < cost[next]) {
					cost[next] = total;
					before[next] = block;
					open.push({total, next});
				}
			}
		}
	}
	if (cost[start] == INT_MAX) {
		return(way);
	}
	for (int block = start; block != goal && block >= 0; block = before[block]) {
		if (block != start) {
			way.push_back(Spots[block]);
		}
	}
	way.push_back(Spots[goal]);
	return(way);
}
