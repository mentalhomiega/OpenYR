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

#include "always.h"

#include "astar.h"

#include "_astar.h"
#include "_map.h"
#include "_rules.h"
#include "cell.h"
#include "dbgprint.h"
#include "foot.h"
#include "globals.h"
#include "perfstat.h"
#include "incdec.h"
#include "infantry.h"
#include "infatype.h"
#include "inline.h"
#include "mouse.h"
#include "overlay.h"
#include "overtype.h"
#include "pathfail.h"
#include "random.h"
#include "rules.h"
#include "scenario.h"
#include "tunnel.h"
#include "tube.h"
#include "unit.h"
#include "unittype.h"
#include "vector.h"

#include "tube.hh"

#include <algorithm>
#include <cstring>
#include <cstdlib>
#include <unordered_map>
#include <xmmintrin.h>
#include <utility>


// A unit whose avoidance is no larger than this pays no heed to threats.
static constexpr double THREAT_AVOIDANCE_LEAST = 0.00001;


/*
**	This is the marker to signify the end of the path list.
*/
#define	END			FACING_NONE

/*
 * EMPTY moves are used to hold the place of eliminated commands.
 */
#define	EMPTY		(FacingType)-2

/*
 * A TUNNEL step is not a direction at all -- it marks the point in the path where
 * the unit passes through a tunnel, so it takes the value just past the last
 * real facing.
 */
#define	TUNNEL		FACING_COUNT



/*=========================================================================*/
/* Define a couple of variables which are private to the module they are   */
/*      declared in.                                                       */
/*=========================================================================*/
unsigned int MapCellStride;

int AStarFacingToOffset[FACING_COUNT];


/// <summary>
/// Fetches the cell that lies one step away in the given direction.
/// This routine understands the tunnel pseudo facing, which steps straight through to the
/// far mouth of the tunnel rather than to a neighboring cell.
/// </summary>
/// <param name="facing">The direction to step in, or TUNNEL to pass through a tunnel.</param>
/// <returns>Returns with the cell stepped into. If a tunnel step is asked for at a cell that
/// has no tunnel, Cell(0,0) is returned.</returns>
inline Cell Next_Cell(Cell const & cell, FacingType facing)
{
	if (facing == TUNNEL) {
		TubeType tube = (TubeType)Map[cell].Tube;
		if (tube != TUBE_NONE) {
			return(Cell(Tubes[tube]->Exit));
		}
		return(Cell(0,0));
	}
	/// Raw index on purpose. The tunnel case is handled above, so the facing is known good
	/// here; routing this through an Adjacent_Cell helper would add a redundant mask.
	return(cell + (AdjacentCell[facing]));
}


/// <summary>
/// Fetches the cell arrived at after following a run of moves.
/// This routine is used by the corner straightening code to work out where a stretch of the
/// move list actually leads. Tunnel moves are followed through to their far mouth.
/// </summary>
/// <param name="count">The number of moves to follow.</param>
/// <returns>Returns with the cell reached at the end of the walk.</returns>
Cell Follow_Path(Cell const & cell, int count, FacingType const * path)
{
	Cell result = cell;
	for (int i = 0; i < count; i++) {
		result = Next_Cell(result, path[i]);
	}
	return(result);
}

/// <summary>
/// Fetches the cell arrived at after following a run of moves.
/// </summary>
/// <param name="count">The number of moves to follow.</param>
/// <returns>Returns with the cell reached at the end of the walk.</returns>
static Cell Follow_Path2(Cell const & cell, int count, FacingType const * path)
{
	Cell result = cell;
	for (int i = 0; i < count; i++) {
		result = Next_Cell(result, path[i]);
	}
	return(result);
}


/// <summary>
/// Fetches the slot in PredictedPath that stands for a cell. Every cell that is not in the map
/// array shares the last slot, as every off-map lookup shares one cell object.
/// </summary>
static int Predicted_Path_Slot(CellClass const * cell)
{
	int cellnum = cell->CellID.X + cell->CellID.Y * MAP_CELL_H;
	if (cellnum >= 0 && cellnum < MAP_CELL_TOTAL && Map.Array[cellnum] == cell) {
		return(cellnum);
	}
	return(MAP_CELL_TOTAL);
}


// Does something stand in the cell, or has reserved it? A verdict on such a cell reads the objects.
static bool Path_Cell_Is_Occupied(CellClass const * cell)
{
	return(cell->Cell_Occupier(false) != NULL || cell->Cell_Occupier(true) != NULL
		|| (cell->Flag.Composite & 0x3F) != 0 || (cell->BridgeFlag.Composite & 0x3F) != 0
		|| cell->InfType != HOUSE_NONE || cell->BridgeInfType != HOUSE_NONE);
}


// Does a wall or crate overlay stand in the cell? Path_Cell_Is_Occupied does not see overlays.
static bool Path_Cell_Has_Wall_Or_Crate(CellClass const * cell)
{
	if (cell->Overlay == OVERLAY_NONE) {
		return(false);
	}
	OverlayTypeClass const * overlay = OverlayTypes[cell->Overlay];
	return(overlay->IsWall || overlay->IsCrate);
}


// Can the verdict on the cell change without a terrain change? Walls and crates come and go with
// objects, so the cell's verdict has to be read again each time.
static bool Path_Cell_Is_Dynamic(CellClass const * cell)
{
	return(Path_Cell_Has_Wall_Or_Crate(cell) || Path_Cell_Is_Occupied(cell));
}


// How often each failed search was logged in this game, by its cells. Update_Map_Dimensions empties both for the next game.
static std::unordered_map<int, unsigned> _RepeatedNoHierarchy;
static std::unordered_map<unsigned __int64, unsigned> _RepeatedFailures;


// Terrain changes are counted per block of 8 by 8 cells.
enum {
	TERRAIN_BLOCKS_WIDE = MAP_CELL_W / 8 + 1,
	TERRAIN_BLOCK_COUNT = TERRAIN_BLOCKS_WIDE * TERRAIN_BLOCKS_WIDE,
};


// The offset in the cell array of the neighbor in each facing.
static int const _offsets[FACING_COUNT] = {
	-MAP_CELL_W,
	-MAP_CELL_W + 1,
	1,
	MAP_CELL_W + 1,
	MAP_CELL_W,
	MAP_CELL_W - 1,
	-1,
	-MAP_CELL_W - 1
};


// The small per facing tie-breaker added to the cost of every step.
static float const _facing_costs[FACING_COUNT] = {
	0.001f, /// FACING_N
	0.005f, /// FACING_NE
	0.002f, /// FACING_E
	0.006f, /// FACING_SE
	0.003f, /// FACING_S
	0.007f, /// FACING_SW
	0.004f, /// FACING_W
	0.008f, /// FACING_NW
};


/// <summary>
/// Counts the occupiers that wait one behind the other, starting with the first one of a cell and going on
/// with the first one of the cell each is about to enter.
/// </summary>
/// <returns>Returns with the length of the line, or CHAIN_LIMIT when it has that many occupiers or more,
/// or ends at something that will not move out of the way.</returns>
int AStarClass::Moving_Chain_Length(CellClass const * cell, bool on_bridge)
{
	int walked[CHAIN_LIMIT];
	int count = 0;
	int rest = CHAIN_LIMIT;

	while (count < CHAIN_LIMIT) {
		// The off-map cell stands for many locations, so its lines are followed each time.
		int const slot = Predicted_Path_Slot(cell);
		int const state = 2 * slot + (on_bridge ? 1 : 0);
		if (slot < MAP_CELL_TOTAL && Chains[state].Stamp == ChainID) {
			rest = Chains[state].Length;
			break;
		}

		FootClass const * occupier = (FootClass const *)cell->Cell_Occupier(on_bridge);
		if (occupier == NULL) {
			rest = 0;
			break;
		}
		if (!occupier->Is_Foot()) {
			break;
		}

		FacingType facing;
		if (occupier->Speed == 0.0) {
			facing = occupier->Path[0];
			if (facing == FACING_NONE) {
				rest = 0;
				break;
			}
			if (facing == FACING_COUNT) {
				break;
			}
		} else {
			facing = occupier->PrimaryFacing.Current().As_Dir8();
		}

		walked[count++] = state;
		cell = &Map[::Adjacent_Cell(occupier->Get_Cell(), facing)];
		on_bridge = cell->IsUnderBridge && (occupier->IsOnBridge || occupier->Get_Cell_Ptr()->Height - cell->Height > 2);
	}

	// Past the limit nothing is known of the rest of the line, only that the first cell's line is that long.
	int const known = count < CHAIN_LIMIT ? count : 1;
	for (int i = 0; i < known && i < count; i++) {
		Chains[walked[i]] = {ChainID, std::min(count - i + rest, (int)CHAIN_LIMIT)};
	}
	return(std::min(count + rest, (int)CHAIN_LIMIT));
}


void AStarClass::Forget_Chains(void)
{
	if (++ChainID == 0) {
		std::fill(Chains.begin(), Chains.end(), ChainMark{0, 0});
		ChainID = 1;
	}
}


/// <summary>
/// Determines the cost of stepping from one cell into the next.
/// The base cost comes from why the destination cell is passable or not. Cells that another
/// object is already about to walk through are priced up, traffic that is itself moving out
/// of the way costs less than a hard blockage, and bridges are made expensive when the
/// search has been asked to keep off them.
/// </summary>
/// <param name="from">The map array slot of the cell being left.</param>
/// <param name="to">The map array slot of the cell being entered.</param>
/// <param name="bridge">Is the step taking place on a bridge deck?</param>
/// <param name="move">The verdict of the object's cell entry test.</param>
/// <returns>Returns with the cost of the step, in nominal cell units.</returns>
double AStarClass::Get_Movement_Cost(CellClass **from, CellClass **to, bool bridge, MoveType move, FootClass * foot)
{
	static float _costs[MOVE_COUNT] = {
		1.0,		// MOVE_OK
		1000.0,		// MOVE_CLOAK
		1.0,		// MOVE_MOVING_BLOCK
		1.0,		/// MOVE_CLOSED_GATE
		60.0,		/// MOVE_FRIENDLY_DESTROYABLE
		20.0,		// MOVE_DESTROYABLE
		8.0,		// MOVE_TEMP
		10000.0		// MOVE_NO
	};

	CellClass * from_cell = from[0];
	CellClass * to_cell = to[0];

	float cost = _costs[move];

	if (move == MOVE_MOVING_BLOCK) {
		bool const clear = Avoidance == AVOIDANCE_NONE && Moving_Chain_Length(to_cell, bridge) < CHAIN_LIMIT;
		if (!clear || Avoidance != AVOIDANCE_NONE) {
			cost = 4.0f;
		}
		if (Avoidance == AVOIDANCE_HARD) {
			cost = 1000.0f;
		}
	}

	if (Is_Predicted_Path(to_cell)) {
		cost = cost * 4.0f;
	}

	if (bridge && IsAvoidBridges) {

		static const int _bridge_cell_offset1[FACING_COUNT] =  { -2,    -2,     0,     1, 1,   1,   0,  -2 };
		static const int _bridge_cell_offset2[FACING_COUNT] =  {  0, -2 * MAP_CELL_W, -2 * MAP_CELL_W, -2 * MAP_CELL_W, 0, MAP_CELL_W, MAP_CELL_W, MAP_CELL_W };

		static const FacingType _bridge_facings[3][3] = {
			{ FACING_NW, FACING_N, FACING_NE },
			{ FACING_W, FACING_NONE, FACING_E },
			{ FACING_SW, FACING_S, FACING_SE }
		};

		float multiplier = 1.0f;

		Cell step(to_cell->CellID - from_cell->CellID);

		unsigned int dir = _bridge_facings[step.Y + 1][step.X + 1];

		CellClass *cell1;
		CellClass *cell2;
		int cell2_offset;

		if (to_cell->IsBridgeEastWest) {
			cell2_offset = _bridge_cell_offset2[(dir - FACING_S) % FACING_COUNT];
			cell1 = to[_bridge_cell_offset2[dir]];
			cell2 = to[cell2_offset];
		} else {
			cell2_offset = _bridge_cell_offset1[(dir - FACING_S) % FACING_COUNT];
			cell1 = to[_bridge_cell_offset1[dir]];
			cell2 = to[cell2_offset];
		}

		if (!cell1->IsUnderBridge) {
			multiplier = 10.0f;
		} else if (cell2->IsUnderBridge) {
			multiplier = 2.0f;
		}

		return(cost * multiplier);

	}
	return(cost);
}


/// <summary>
/// Prices a step between two neighboring cells: the cost of the cell's verdict, scaled, plus the
/// tie-breaker of the facing.
/// </summary>
float AStarClass::Step_Cost(CellClass ** from, CellClass ** to, bool bridge, MoveType move, FootClass * foot, FacingType face)
{
	return(Price_Step(Get_Movement_Cost(from, to, bridge, move, foot), face));
}


float AStarClass::Price_Step(double cost, FacingType face) const
{
	return((float)(cost * MovementCostMultiplier + _facing_costs[face]));
}


/// <summary>
/// Reads what the entry test asks of the mover before it looks at what stands in the cell. The rules hold
/// while the mover and the lands do not change, so for one search.
/// </summary>
void AStarClass::Read_Step_Rules(FootClass * foot, StepRules & rules)
{
	rules.IsInfantry = foot->RTTI == RTTI_INFANTRY;
	rules.IsUsable = Is_Terrain_Mover(foot);
	rules.IsHeldOnMap = foot->IsLocked && !ScenarioInit && !foot->Is_Allowed_To_Leave_Map();
	bool const is_ground_ignored = rules.IsInfantry && foot->IsTethered;
	for (int land = 0; land < LAND_COUNT; land++) {
		rules.IsClosed[land] = !is_ground_ignored && Ground[land].Cost[foot->TClass->Speed] == 0;
	}
	for (int face = FACING_FIRST; face < FACING_COUNT; face++) {
		rules.StepCost[face] = Price_Step(1.0f, (FacingType)face);
	}
}


// Do the levels, the bridges and the edge of the map allow the step, whatever the ground is and whatever stands
// in the cell? `bridge` is set to true when the ground of the cell does not matter to the step.
bool AStarClass::Is_Step_Open(StepRules const & rules, CellClass const * cell, CellClass const * from, bool & bridge) const
{
	int height = CurrentCellHeight;
	bridge = cell->IsUnderBridge && abs(height - cell->Height) > 1;
	return(cell->Can_Step_Into(from, height, bridge) && (!rules.IsHeldOnMap || Map.In_Local_Radar(cell)));
}


/// <summary>
/// Gives the mover's Can_Enter_Cell verdict for a step from one cell into the next, at the height the
/// search stands at.
/// </summary>
MoveType AStarClass::Enter_Verdict(StepRules const & rules, FootClass * foot, CellClass const * cell, FacingType face, CellClass const * from)
{
	if (!rules.IsUsable || face == TUNNEL || CurrentCellHeight == -1 || cell->Tube != TUBE_NONE || from->Tube != TUBE_NONE) {
		return(foot->Can_Enter_Cell(cell, face, CurrentCellHeight, from, UseLocomotorEnterCheck));
	}

	MoveType move = MOVE_OK;
	if (!rules.IsInfantry || CurrentCellHeight - cell->Height <= InfantryClass::FREE_DROP_LEVELS) {
		bool bridge;
		if (!Is_Step_Open(rules, cell, from, bridge)) {
			move = MOVE_NO;
		} else if (!Path_Cell_Is_Dynamic(cell)) {
			move = bridge || !rules.IsClosed[cell->Land_Type()] ? MOVE_OK : MOVE_NO;
		} else if (rules.IsInfantry) {
			move = ((InfantryClass const *)foot)->Occupied_Cell_Verdict(cell, CurrentCellHeight, bridge);
		} else {
			move = ((UnitClass const *)foot)->Occupied_Cell_Verdict(cell, face, CurrentCellHeight, bridge, MOVE_OK);
		}
	}

	if (IsHierCacheChecked && foot->Can_Enter_Cell(cell, face, CurrentCellHeight, from, UseLocomotorEnterCheck) != move) {
		DebugString("AStar cell check: DIFFERENCE for %s from %d,%d at height %d into %d,%d\n", foot->TClass->Name(), from->CellID.X, from->CellID.Y, CurrentCellHeight, cell->CellID.X, cell->CellID.Y);
	}
	return(move);
}


/// <summary>
/// Finds a path between two cells at the individual cell level.
/// This is the real A* search. Cells are expanded outward from the start until the
/// destination is reached or the effort allowance runs out, and the resulting move list is
/// then straightened and optimized. When the hierarchical search has already run, the
/// expansion is confined to the corridor it marked out.
/// </summary>
/// <param name="moves">Buffer that receives the facing commands making up the path.</param>
/// <param name="max_loops">The most cells the search may expand, or a negative value to let
/// it run until the queue is exhausted.</param>
/// <param name="with_hs">Should the search be confined to the hierarchical corridor?</param>
/// <returns>Returns with a pointer to the path found, or NULL if there is no route.</returns>
PathStruct * AStarClass::Find_Path_Regular(Cell const & from, Cell const & to, FootClass *foot, FacingType *moves, int max_loops, bool with_hs)
{
	FacingType face;

	int tries = 0;
	RegularTries = 0;
	Forget_Chains();

	int const goal_slot = MAP_CELL_W * to.Y + to.X;
	int const start_slot = MAP_CELL_W * from.Y + from.X;
	// A cell outside the cell grid has no path; gamemd reads past the cell array there.
	if (goal_slot < 0 || goal_slot >= MAP_CELL_TOTAL || start_slot < 0 || start_slot >= MAP_CELL_TOTAL) {
		Abort_Fail_Record();
		static int logged = 0;
		if (logged < 10) {
			logged++;
			DebugString("Path search for %s from %d,%d to %d,%d: a cell is outside the cell grid; no path.\n", foot != NULL ? foot->TClass->Name() : "nothing", from.X, from.Y, to.X, to.Y);
		}
		return(NULL);
	}
	CellClass ** to_pptr = &Map.Array[goal_slot];
	CellClass ** from_pptr = &Map.Array[start_slot];

	CellClass * to_ptr = *to_pptr;
	CellClass * from_ptr = *from_pptr;

	if (!from_ptr || !to_ptr) {
		Abort_Fail_Record();
		return(NULL);
	}

	if (Recorder != NULL) {
		Note_Search_Cell(start_slot, from_ptr);
		Note_Search_Cell(goal_slot, to_ptr);
	}

	DestCellHeight = (foot->RTTI == RTTI_AIRCRAFT || !to_ptr->IsUnderBridge) ? to_ptr->Height : to_ptr->Height + BRIDGE_CELL_HEIGHT;

	if (foot->RTTI == RTTI_AIRCRAFT || !foot->IsOnBridge) {
		CurrentCellHeight = from_ptr->Height;
	} else {
		CurrentCellHeight = from_ptr->Height + BRIDGE_CELL_HEIGHT;
	}

	if (foot->TClass->IsTrain) {
		if (from_ptr->IsUnderBridge) {
			if (abs(foot->PositionCoord.Z / LEVEL_LEPTON_H - CurrentCellHeight) > 2) {
				CurrentCellHeight += BRIDGE_CELL_HEIGHT;
			}
		}
	}

	ObjectSpeed = foot->TClass->Speed;
	HierNodeIndex = 0;
	HierLastNodeCell = from;
	int * fine_final_ids = HierOnPath[0];
	std::optional<OpenNode> working_node = Create_Node(NULL, from_pptr, to, 0.0);
	StepRules rules;
	Read_Step_Rules(foot, rules);

	if (from == to && CurrentCellHeight == DestCellHeight) {
		return(NULL);
	}

	if (Avoidance != AVOIDANCE_NONE) {
		Apply_Path_Collision_Avoidance(foot);
	}
	int start_index = from_ptr->CellID.X + MapCellStride * from_ptr->CellID.Y;
	(CurrentCellHeight > from_ptr->Height ? RegularBridgeVisits : RegularVisits)[start_index] = {UniqueID, 0.0f};

	bool is_train = false;
	if (foot->TClass->IsTrain) {
		is_train = true;
		for (face = FACING_FIRST; face <= FACING_COUNT; face++) {
			int facing_diff = foot->PrimaryFacing.Current().As_Dir8() - face;
			int abs_diff = abs(facing_diff);
			if (abs_diff > FACING_E && abs_diff < FACING_W && face != FACING_COUNT) {
				CellClass * neighbor = from_pptr[_offsets[face]];
				int neighbor_index = neighbor->CellID.X + MapCellStride * neighbor->CellID.Y;
				(CurrentCellHeight > neighbor->Height + 1 ? RegularBridgeVisits : RegularVisits)[neighbor_index] = {UniqueID, 0.0f};
			}
		}
	}

	bool is_passive = foot->RTTI == RTTI_UNIT && ((UnitClass *)foot)->Class->IsPassive;

	if (max_loops < 0) {
		max_loops = (USHRT_MAX - 8);
	}

	RegularNode * working = &RegularNodes->Nodes[working_node->NodeIndex];
	while (working_node && tries < max_loops) {
		CellClass ** working_from = working->CellSlot;
		if (working_from == to_pptr && working->CellHeight == DestCellHeight) {
			break;
		}
		Cell & from_id = working_from[0]->CellID;
		std::optional<OpenNode> temp_node;
		int from_index = from_id.X + MapCellStride * from_id.Y;

		// Start the neighbours' cache misses together; the loop below reads each of these.
		for (int ahead = FACING_FIRST; ahead < FACING_COUNT; ahead++) {
			char const * neighbor_ptr = (char const *)working_from[_offsets[ahead]];
			_mm_prefetch(neighbor_ptr, _MM_HINT_T0);
			_mm_prefetch(neighbor_ptr + 64, _MM_HINT_T0);
			if (with_hs) {
				_mm_prefetch((char const *)&Map.CellSubzones[from_index + AStarFacingToOffset[ahead]], _MM_HINT_T0);
			}
			_mm_prefetch((char const *)&RegularVisits[from_index + AStarFacingToOffset[ahead]], _MM_HINT_T0);
		}
		// The best node of the queue is the next one unless this one finds a better neighbour.
		if (OpenNode const * next = RegularQueue->Front()) {
			CellClass ** const next_slot = RegularNodes->Nodes[next->NodeIndex].CellSlot;
			for (int ahead = FACING_FIRST; ahead < FACING_COUNT; ahead++) {
				char const * neighbor_ptr = (char const *)next_slot[_offsets[ahead]];
				_mm_prefetch(neighbor_ptr, _MM_HINT_T0);
				_mm_prefetch(neighbor_ptr + 64, _MM_HINT_T0);
			}
		}
		double const next_visit_cost = working->MovementCost + 1.009;

		for (face = FACING_FIRST; face <= FACING_COUNT; face++) {

			CellClass ** neighbor_slot;
			if (face == TUNNEL) {
				int tube = (*working_from)->Tube;
				if (tube != -1) {
					int const exit_slot = Map.Cell_Slot(Tubes[tube]->Exit);
					if (exit_slot == -1) {
						continue;
					}
					neighbor_slot = &Map.Array[exit_slot];
				} else {
					static CellClass * NoneCell = NULL;
					neighbor_slot = &NoneCell;
				}
			} else {
				neighbor_slot = &working_from[_offsets[face]];
			}

			CellClass * neighbor_cell = *neighbor_slot;
			CellClass ** working_to = neighbor_slot;

			if (neighbor_cell == NULL) {
				continue;
			}

			int const neighbor_array_slot = (int)(neighbor_slot - &Map.Array[0]);
			bool neighbor_dirty = false;
			if (Recorder != NULL) {
				neighbor_dirty = Note_Search_Cell(neighbor_array_slot, neighbor_cell);
			}

			Cell & neighbor_id = neighbor_cell->CellID;
			int node_index;
			if (face != TUNNEL) {
				node_index = from_index + AStarFacingToOffset[face];
			} else {
				node_index = neighbor_cell->CellID.X + MapCellStride * neighbor_cell->CellID.Y;
			}

			bool base_level = !neighbor_cell->IsUnderBridge || abs(CurrentCellHeight - neighbor_cell->Height) <= 1;

			VisitMark & visit = (base_level ? RegularVisits : RegularBridgeVisits)[node_index];
			bool const is_visited = visit.Stamp == UniqueID;

			// A visited cell is not taken a second time, so what follows matters only to a record of the
			// search and to a blocked goal, beside which the search ends.
			if (is_visited && Recorder == NULL && neighbor_slot != to_pptr) {
				continue;
			}

			// Only a corridor asks for the zone, and the lookup is a cache miss of its own.
			int const subzone_id = with_hs ? Map.CellSubzones[Map.Get_Cell_Zone_Index(neighbor_id)].SubzoneID[SUBZONE_FINE] : -1;
			if (with_hs && fine_final_ids[subzone_id] != UniqueID && base_level) {
				bool const adjacent = neighbor_cell->AdjacentObjectCount != 0;
				if (Recorder != NULL) {
					Recorder->Note_Adjacent(neighbor_array_slot, adjacent);
				}
				if (!adjacent) {
					continue;
				}
			}

			if (is_visited && next_visit_cost > visit.Cost) {
				continue;
			}
			MoveType move = Enter_Verdict(rules, foot, neighbor_cell, face, *working_from);
			if (is_train && move < MOVE_NO) {
				move = MOVE_OK;
			}

			float movement_cost;
			if (move == MOVE_OK && face != TUNNEL && PredictedPathCount == 0 && (base_level || !IsAvoidBridges)) {
				movement_cost = rules.StepCost[face];
			} else if (face != TUNNEL) {
				movement_cost = Step_Cost(working_from, working_to, base_level == 0, move, foot, face);
			} else {
				CellClass & from_cell = *working_from[0];
				CellClass & to_cell = *neighbor_cell;
				int dx = ((int)from_cell.CellID.X - (int)to_cell.CellID.X);
				int dy = ((int)from_cell.CellID.Y - (int)to_cell.CellID.Y);
				movement_cost = std::max(abs(dy), abs(dx));
			}

			if (neighbor_dirty) {
				PathFailProbe probe;
				probe.Neighbor = neighbor_array_slot;
				probe.From = (int)(working_from - &Map.Array[0]);
				probe.Height = CurrentCellHeight;
				probe.Cost = face != TUNNEL ? movement_cost : 0.0f;
				probe.Face = (signed char)face;
				probe.Move = (signed char)move;
				probe.Kind = PATHFAIL_PROBE_SEARCH;
				Recorder->Note_Probe(probe);
			}

			if (move < MOVE_NO) {
				if (is_visited) {
					continue;
				}

				/*
				 * The pool is handed out and never released within a pass, and nothing else
				 * bounds how many cells a pass may reach. Passing the cell over costs the
				 * search a route. Writing past the pool would land on the count of what it
				 * holds.
				 */
				if (RegularNodes->ActiveCount >= ARRAY_SIZE(RegularNodes->Nodes)) {
					continue;
				}

				/*
				 * The destination is tested before a node is expanded, so a node at the
				 * limit can still finish a path; it just cannot extend one.
				 */
				if (working->PathLength >= PATH_LENGTH_MAX) {
					continue;
				}

				OpenNode new_node = Create_Node(working, working_to, to, movement_cost);
				if (!temp_node) {
					temp_node = new_node;
				} else {
					if (new_node.Score < temp_node->Score) {
						RegularQueue->Insert(*temp_node);
						temp_node = new_node;
					} else {
						RegularQueue->Insert(new_node);
					}
				}

				visit = {UniqueID, RegularNodes->Nodes[new_node.NodeIndex].MovementCost};
				// gamemd reads the entry past the corridor, which holds an earlier search's value.
				bool const next_is_known = !IsWorker || HierNodeIndex + 1 < HierSubzonePathCount[SUBZONE_FINE];
				if (with_hs && next_is_known && subzone_id == HierSubzonePath[SUBZONE_FINE][HierNodeIndex + 1]) {
					HierNodeIndex++;
					HierLastNodeCell = neighbor_cell->CellID;
				}
			} else if (working_to == to_pptr && !is_passive) {
				if (abs(CurrentCellHeight - DestCellHeight) <= 1) {
					goto breakout;
				}
			}
		}

		if (temp_node) {
			working_node = RegularQueue->Replace_Root(*temp_node);
		} else {
			working_node = RegularQueue->Extract_Min();
		}

		if (working_node) {
			working = &RegularNodes->Nodes[working_node->NodeIndex];
			CurrentCellHeight = working->CellHeight;
		}
		tries++;
	}

breakout:

	RegularTries = tries;
	if (tries == 10000 || !working_node || tries == max_loops || working->PathLength < 2) {
		if (Avoidance != AVOIDANCE_NONE) {
			Apply_Path_Collision_Avoidance(foot);
		}
		return(NULL);
	}

	PathStruct * final_path = Build_Final_Path(*working_node, moves);
	Cut_Corners(final_path, foot);

	/*
	**	Optimize the move list but only necessary if
	**	diagonal moves are allowed.
	*/
	Optimize_Moves(final_path, foot);

	if (Avoidance != AVOIDANCE_NONE) {
		Apply_Path_Collision_Avoidance(foot);
	}
	return(final_path);
}


// The height a mover stands at once it has stepped into a cell: the ground, or the bridge deck over it.
static int Step_Height(CellClass const * cell, CellClass const * from, int from_height)
{
	if (cell->IsUnderBridge) {
		bool const onto_deck = from->IsUnderBridge ? from_height == from->Height + BRIDGE_CELL_HEIGHT
			: abs((cell->Height - from_height) + BRIDGE_CELL_HEIGHT - 1) <= 1;
		if (onto_deck) {
			return(cell->Height + BRIDGE_CELL_HEIGHT);
		}
	}
	return(cell->Height);
}


// The height a ground mover has to reach a goal at: the bridge deck where there is one.
static int Goal_Height(CellClass const * cell)
{
	return(cell->IsUnderBridge ? cell->Height + BRIDGE_CELL_HEIGHT : cell->Height);
}


// Gamemd_Sqrt(dx * dx + dy * dy), from a table for the distances found on a map.
static float Straight_Distance(int dx, int dy)
{
	static std::vector<float> const table = [] {
		std::vector<float> built(MAP_CELL_W * MAP_CELL_H);
		for (int y = 0; y < MAP_CELL_H; y++) {
			for (int x = 0; x < MAP_CELL_W; x++) {
				built[y * MAP_CELL_W + x] = Gamemd_Sqrt(x * x + y * y);
			}
		}
		return(built);
	}();
	if (dx < MAP_CELL_W && dy < MAP_CELL_H) {
		return(table[dy * MAP_CELL_W + dx]);
	}
	return(Gamemd_Sqrt(dx * dx + dy * dy));
}


/// <summary>
/// Creates a search node for a cell reached from a parent node.
/// The node carries the running movement cost plus an estimate of what remains, and those
/// together decide its priority in the open queue. Cell height is carried over from the
/// parent so that stepping onto and off of bridge decks is tracked.
/// </summary>
/// <param name="parent">The node this cell was reached from, or NULL for the start cell.</param>
/// <param name="cell">The map array slot of the cell the node stands for.</param>
/// <param name="to">The destination cell, used to estimate the remaining cost.</param>
/// <param name="movement_cost">The cost of the step from the parent into this cell.</param>
/// <returns>Returns with the new open set entry, naming a cell record taken from the pool.</returns>
AStarClass::OpenNode AStarClass::Create_Node(RegularNode * parent, CellClass ** cell, Cell const & to, float movement_cost)
{
	OpenNode open_node;
	open_node.NodeIndex = RegularNodes->ActiveCount++;
	RegularNode & node = RegularNodes->Nodes[open_node.NodeIndex];
	node.CellSlot = cell;
	node.Parent = parent;

	if (parent != NULL) {
		node.CellHeight = Step_Height(*cell, *parent->CellSlot, parent->CellHeight);
		node.MovementCost = movement_cost + parent->MovementCost;
		node.PathLength = parent->PathLength + 1;
	} else {
		node.CellHeight = CurrentCellHeight;
		node.MovementCost = 0.0f;
		node.PathLength = 1;
	}

	Cell & cell_id = (*cell)->CellID;
	int dx = abs(cell_id.X - to.X);
	int dy = abs(cell_id.Y - to.Y);

	open_node.Score = node.MovementCost + Straight_Distance(dx, dy);
	return(open_node);
}


/// <summary>
/// Prepares the pathfinder for a fresh search.
/// The node pools and queues are emptied and the search identifier is bumped, which
/// invalidates every visit stamp at a stroke. Only when that identifier wraps around does
/// the routine have to clear the tables for real.
/// </summary>
void AStarClass::Clear(void)
{
	int i;
	RegularNodes->ActiveCount = 0;
	RegularQueue->Clear();

	HierQueue->Clear();

	UniqueID++;

	if (UniqueID == 0) {
		for (i = MapCellStride * MapCellStride - 1; i >= 0; i--) {
			RegularVisits[i].Stamp = 0;
			RegularBridgeVisits[i].Stamp = 0;
		}

		for (i = 0; i < ARRAY_SIZE(HierOnPath); i++) {
			int * final_ids = HierOnPath[i];
			int count = Map.SubzoneTrackingEntryCount[i];
			for (int j = count - 1; j >= 0; j--) {
				final_ids[j] = 0;
			}
			std::fill(HierVisits[i].begin(), HierVisits[i].end(), VisitMark{});
		}

		UniqueID++;
	}
}


/// <summary>
/// Creates the pathfinder and allocates its node pools.
/// The per cell and per subzone tables are not built here -- they depend on the size of the
/// map, so Update_Map_Dimensions and Reset supply them once a map exists.
/// </summary>
AStarClass::AStarClass(void) :
	field_0(false),
	IsAvoidBridges(false),
	field_2(false),
	IsAvoidPathCollision(true),
	MovementCostMultiplier(1),
	UseLocomotorEnterCheck(true),
	UniqueID(-1),
	ObjectSpeed(-1),
	IsHSEnabled(true),
	Avoidance(AVOIDANCE_NONE),
	HierNodeIndex(-1),
	HierLastNodeCell(0,0),
	HierCacheGeneration(1),
	HierCache(new HierCacheEntry[HIER_CACHE_SLOTS]),
	IsHierCacheEnabled(true),
	IsHierCacheChecked(false),
	HierCacheLookups(0),
	HierCacheHits(0),
	HierCacheCompared(0),
	HierCacheDifferences(0),
	PredictedPath(MAP_CELL_TOTAL + 1, 0),
	PredictedPathCount(0),
	IsQuiet(false),
	IsWorker(false),
	FailCache(new PathFailCache(MAP_CELL_TOTAL)),
	Recorder(NULL),
	IsFailCacheEnabled(true),
	IsFailCacheChecked(false),
	RecordSpeed(0),
	FailHits(0),
	FailRecords(0),
	FailCompared(0),
	FailDifferences(0),
	FailClosureHits(0),
	FailLogDifferences(0),
	FailSharedHits(0),
	TerrainEpochs(SPEED_COUNT * TERRAIN_BLOCK_COUNT, 0),
	TerrainBlockStamp(TERRAIN_BLOCK_COUNT, 0),
	ClosureStamp(2 * MAP_CELL_TOTAL, 0),
	ClosureID(0),
	NextUnreachedGoal(0),
	RegularTries(0),
	Chains(2 * MAP_CELL_TOTAL + 2, ChainMark{0, 0}),
	ChainID(0),
	DimensionSerial(0),
	ResetSerial(0),
	FollowedDimensionSerial(0),
	FollowedResetSerial(0),
	FollowedCacheGeneration(0)
{
	// Debug switches: OPENYR_ASTAR_CACHE=0 turns the corridor cache off, OPENYR_ASTAR_CHECK=1 runs
	// the full search beside every cache hit and logs any difference.
	char const * cache_env = std::getenv("OPENYR_ASTAR_CACHE");
	IsHierCacheEnabled = cache_env == NULL || cache_env[0] != '0';
	char const * check_env = std::getenv("OPENYR_ASTAR_CHECK");
	IsHierCacheChecked = check_env != NULL && check_env[0] == '1';

	// OPENYR_PATHFAIL_CACHE=0 turns the failure cache off; OPENYR_PATHFAIL_CHECK=1 runs the real search
	// beside every hit and logs any difference.
	char const * fail_env = std::getenv("OPENYR_PATHFAIL_CACHE");
	IsFailCacheEnabled = fail_env == NULL || fail_env[0] != '0';
	char const * fail_check_env = std::getenv("OPENYR_PATHFAIL_CHECK");
	IsFailCacheChecked = fail_check_env != NULL && fail_check_env[0] == '1';
	std::fill(std::begin(LogContext), std::end(LogContext), 0);

	FinalPath = PathStruct();

	RegularQueue = new PriorityQueueClass<OpenNode>(65536);
	HierQueue = new PriorityQueueClass<OpenNode>(10000);
	RegularNodes = new RegularNodePool;

	RegularNodes->ActiveCount = 0;
	RegularQueue->Clear();
	HierQueue->Clear();

	for (int i = 0; i < 3; i++) {
		HierOnPath[i] = NULL;
		HierBannedEdges[i].clear();
		memset(HierSubzonePath[i], 0, sizeof(HierSubzonePath[i]));
		HierSubzonePathCount[i] = 0;
	}
	HierNodePool.reserve(10000);
}


/// <summary>
/// Destroys the pathfinder, releasing its node pools and search tables.
/// </summary>
AStarClass::~AStarClass(void)
{
	delete FailCache;
	FailCache = NULL;

	delete [] HierCache;
	HierCache = NULL;

	delete RegularQueue;
	RegularQueue = NULL;

	delete HierQueue;
	HierQueue = NULL;

	if (RegularNodes != NULL) {
		delete RegularNodes;
	}
	RegularNodes = NULL;

	for (int i = 0; i < 3; i++) {
		if (HierOnPath[i]) {
			delete [] HierOnPath[i];
			HierOnPath[i] = NULL;
		}
	}

}


/// <summary>
/// Determines the facing that leads from one cell to a neighboring one.
/// </summary>
/// <returns>Returns with the facing to step from the first cell to the second. If the cells
/// are not neighbors, FACING_COUNT is returned.</returns>
FacingType Facing_Between(Cell const & cell1, Cell const & cell2)
{
	static FacingType _table[3][3] = {
		{ FACING_SE, FACING_S, FACING_SW },
		{ FACING_E, FACING_NONE, FACING_W },
		{ FACING_NE, FACING_N, FACING_NW }
	};

	if (abs(cell2.Y - cell1.Y) <= 1 && abs(cell2.X - cell1.X) <= 1) {
		return(_table[cell2.Y - cell1.Y + 1][cell2.X - cell1.X + 1]);
	}
	return(FACING_COUNT);
}


/// <summary>
/// Builds the final move list from a completed search.
/// This routine walks the chain of search nodes back to the start, filling in the facing
/// commands and the cell heights that the locomotors will follow.
/// </summary>
/// <param name="final_node">The search node the destination was reached on.</param>
/// <param name="moves">Buffer that receives the facing commands.</param>
/// <returns>Returns with a pointer to the completed path control structure.</returns>
/// <remarks>Each pathfinder has one path control structure, so building a new path with it
/// invalidates the last one this routine handed out.</remarks>
PathStruct * AStarClass::Build_Final_Path(OpenNode const & final_node, FacingType * moves)
{
	PathStruct & path = FinalPath;

	RegularNode * current = &RegularNodes->Nodes[final_node.NodeIndex];
	int const length = current->PathLength;
	path.Cost			= int(final_node.Score);
	path.Length 		= length;
	path.Overlap		= 0;
	path.LastOverlap.X	= 0;
	path.LastOverlap.Y	= 0;
	path.Command 		= moves;
	path.Height			= FinalHeights;

	RegularNode * parent = current->Parent;

	for (int i = (length - 2); i >= 0; i--) {
		if (parent != NULL) {
			FinalHeights[i] = parent->CellHeight;
			moves[i] = Facing_Between((*current->CellSlot)->CellID, (*parent->CellSlot)->CellID);
		}
		current = current->Parent;
		parent = parent->Parent;
	}

	moves[length - 1] = FACING_NONE;

	path.Start = (*current->CellSlot)->CellID;

	if (path.Cost == 0) {
		path.Cost = 1;
	}
	return(&path);
}


/// <summary>
/// Resizes the search tables to suit a new map size.
/// The regular search keeps a visit stamp and a running cost for every cell, and the facing
/// to index offsets depend on the width of the playfield, so all of them are rebuilt here.
/// </summary>
/// <param name="dimensions">The new playable area of the map.</param>
/// <remarks>Call this routine whenever the map dimensions change, before any path is
/// requested.</remarks>
void AStarClass::Update_Map_Dimensions(Rect const & dimensions)
{
	MapCellStride = dimensions.Height + dimensions.Width + 1;

	AStarFacingToOffset[FACING_N]	= -MapCellStride;
	AStarFacingToOffset[FACING_NE]	= 1 - MapCellStride;
	AStarFacingToOffset[FACING_E]	= +1;
	AStarFacingToOffset[FACING_SE]	= MapCellStride + 1;
	AStarFacingToOffset[FACING_S]	= +MapCellStride;
	AStarFacingToOffset[FACING_SW]	= MapCellStride - 1;
	AStarFacingToOffset[FACING_W]	= -1;
	AStarFacingToOffset[FACING_NW]	= -1 - MapCellStride;

	DimensionSerial++;
	Size_Search_Tables();

	_RepeatedNoHierarchy.clear();
	_RepeatedFailures.clear();
}


void AStarClass::Size_Search_Tables(void)
{
	Invalidate_Hierarchical_Cache();

	int count = MapCellStride * MapCellStride;

	/*
	 * A search reads a cell's stamp before writing one, and only a wrap of UniqueID clears
	 * these tables, so they have to start at a value no search can own.
	 */
	RegularBridgeVisits.assign(count, VisitMark{0, 0.0f});
	RegularVisits.assign(count, VisitMark{0, 0.0f});
}


void AStarClass::Follow(AStarClass const & main)
{
	if (FollowedDimensionSerial != main.DimensionSerial) {
		FollowedDimensionSerial = main.DimensionSerial;
		Size_Search_Tables();
	}
	if (FollowedResetSerial != main.ResetSerial) {
		FollowedResetSerial = main.ResetSerial;
		Reset();
	}
	if (FollowedCacheGeneration != main.HierCacheGeneration) {
		FollowedCacheGeneration = main.HierCacheGeneration;
		Invalidate_Hierarchical_Cache();
	}
}


bool AStarClass::Is_Predicted_Path(CellClass const * cell) const
{
	return(PredictedPathCount != 0 && PredictedPath[Predicted_Path_Slot(cell)] != 0);
}


void AStarClass::Toggle_Predicted_Path(CellClass const * cell)
{
	unsigned char & mark = PredictedPath[Predicted_Path_Slot(cell)];
	mark ^= 1;
	PredictedPathCount += mark ? 1 : -1;
}


/// <summary>
/// Toggles the predicted path marks used for collision avoidance.
/// This routine flags the cells that objects in the way are themselves about to walk
/// through, so the search prices those cells up and steers around them. Find_Path_Regular
/// calls it once before searching and once afterwards, the second call taking down the
/// marks the first put up.
/// </summary>
/// <param name="foot">The object about to be pathed.</param>
/// <remarks>Every call flips the marks, so calls must come in pairs or this pathfinder's
/// next search starts with stale marks.</remarks>
void AStarClass::Apply_Path_Collision_Avoidance(FootClass * foot)
{
	if (IsAvoidPathCollision) {
		Cell current_cell = foot->Get_Cell();
		CellClass * current_cell_ptr = &Map[current_cell];
		CellClass * next_cell_ptr = &Map[::Adjacent_Cell(current_cell, foot->PrimaryFacing.Current().As_Dir8())];

		FootClass * blocker;
		bool on_bridge;
		if (next_cell_ptr->IsUnderBridge && (abs(current_cell_ptr->Height - next_cell_ptr->Height) > 3 || foot->IsOnBridge)) {
			blocker = (FootClass *)next_cell_ptr->Cell_Bridge_Occupier();
			on_bridge = true;
		} else {
			blocker = (FootClass *)next_cell_ptr->Cell_Occupier();
			on_bridge = false;
		}
		if (blocker == NULL) {
			blocker = Find_Moving_Blocker(next_cell_ptr->CellID, next_cell_ptr->Height + (on_bridge ? BRIDGE_CELL_HEIGHT : 0));
		}

		bool marked_path = false;
		const TechnoTypeClass * foot_type = foot->TClass;

		while (blocker != NULL) {
			if (blocker->RTTI == RTTI_UNIT || blocker->RTTI == RTTI_INFANTRY) {

				int index = 0;
				Cell blocker_cell = blocker->LastPathingCell;
				const TechnoTypeClass * blocker_type = blocker->TClass;

				if (Avoidance == AVOIDANCE_HARD || (foot_type != blocker_type && foot_type->MaxSpeed > blocker_type->MaxSpeed && Map.In_Local_Radar(blocker_cell, true))) {
					if (blocker->RTTI == RTTI_UNIT) {
						if (blocker->Path[0] == FACING_NONE || blocker->Path[1] == FACING_NONE) {
							blocker = (FootClass *)blocker->Next;
							continue;
						}
					} else {
						if (blocker->Path[0] == FACING_NONE || blocker->Path[1] == FACING_NONE || blocker->Path[2] == FACING_NONE) {
							blocker = (FootClass *)blocker->Next;
							continue;
						}
					}
				} else {
					blocker = (FootClass *)blocker->Next;
					continue;
				}

				marked_path = true;
				while (index < ARRAY_SIZE(blocker->Path) && blocker->Path[index] != FACING_NONE) {
					blocker_cell = Next_Cell(blocker_cell, blocker->Path[index]);
					Toggle_Predicted_Path(&Map[blocker_cell]);
					index++;
				}
			}
			blocker = (FootClass *)blocker->Next;
		}

		if (!marked_path && Avoidance == AVOIDANCE_SOFT) {
			Avoidance = AVOIDANCE_NONE;
			return;
		}

		for (int x = -2; x < 3; x++) {
			for (int y = -2; y < 3; y++) {
				CellClass * cellptr = &Map[next_cell_ptr->Fetch_CellID() + Cell(x, y)];
				if (cellptr->Flag.Composite && cellptr->Fetch_CellID() != current_cell) {
					Toggle_Predicted_Path(cellptr);
				}
			}
		}

		Toggle_Predicted_Path(next_cell_ptr);
	}
}


/// <summary>
/// Finds an object that is heading for the given cell.
/// This routine is used by the collision avoidance code when a cell looks empty but
/// something nearby has already laid claim to it. The neighborhood is swept and each foot
/// object asked whether it is moving to the spot.
/// </summary>
/// <param name="cell">The cell being contested.</param>
/// <param name="cell_height">The height of that cell, so bridge decks are told apart from
/// the ground beneath them.</param>
/// <returns>Returns with a pointer to the object heading there, or NULL if none is.</returns>
FootClass * AStarClass::Find_Moving_Blocker(Cell const & cell, int cell_height)
{
	Coord coord = Coord(cell, 0);
	coord.Z = cell_height * LEVEL_LEPTON_H;
	for (int y = -2; y < 3; y++) {
		for (int x = -2; x < 3; x++) {
			CellClass & neighbor = Map[Cell(x,y) + cell];
			FootClass * occupier = (FootClass *)neighbor.Cell_Occupier(neighbor.IsUnderBridge && abs(neighbor.Height - cell_height) > 2);
			while (occupier != NULL) {
				if (occupier->Is_Foot()) {
					if (occupier->Locomotion->Is_Moving_Here(coord)) {
						return(occupier);
					}
				}
				occupier = (FootClass *)occupier->Next;
			}
		}
	}
	return(NULL);
}


/// <summary>
/// Converts a map cell into a rotated playfield index.
/// This routine flattens the diamond shaped playable area onto a plain array, so that code
/// keeping one entry per playable cell can index it directly.
/// </summary>
/// <returns>Returns with the index of the cell within the playfield array.</returns>
int Map_Cell_Index(Cell const & cell)
{
	return(((cell.X - cell.Y + Map.PlayRect.Width - 1) >> 1) + Map.PlayRect.Width * (cell.X - Map.PlayRect.Width + cell.Y - 1));
}


/// <summary>
/// Fetches the number of entries a rotated playfield array needs.
/// </summary>
/// <returns>Returns with the number of cell slots the playfield index covers.</returns>
int Map_Cell_Count(void)
{
	return((2 * Map.PlayRect.Width) * (Map.PlayRect.Height + 4));
}


/// <summary>
/// Straightens the right angle corners out of a finished path.
/// This routine scans the completed move list for a pair of perpendicular runs and hands
/// each one it finds to Try_Diagonal_Shortcut, which cuts the corner with a diagonal where
/// the terrain allows. Find_Path_Regular calls this before the move list is optimized.
/// </summary>
/// <param name="path">The finished path to straighten.</param>
/// <param name="foot">The object the path was built for.</param>
void AStarClass::Cut_Corners(PathStruct * path, FootClass * foot)
{
	int max_len = path->Length;

	/*
	**	Account for trailing end of list command, so reduce the maximum
	**	allowed legal commands to reflect this.
	*/
	max_len--;

	FacingType leg2_dir = FACING_NONE; /// The direction of the second part of the corner

	unsigned int * heights = path->Height;
	FacingType * moves = path->Command;
	Cell source = path->Start;

	int leg1_start = 0;
	int leg2_start = 0;

	bool found_corner = false;

	int leg1_len = 0;
	int leg2_len = 0;

	Cell start_cell = source;  /// Where does the corner we're straightening start
	Cell cursor_cell = source; /// Where we are currently

	FacingType leg1_dir = FACING_NONE; /// The direction of the first part of the corner

	/*
	 * Scan through the finalized move list looking for a turn pattern
	 * that can be replaced by a diagonal shortcut.
	 */
	while (leg1_start + leg1_len < max_len && leg2_start + leg2_len < max_len) {

		/*
		 * Normal scanning state - accumulate a straight segment until
		 * a turn suitable for diagonal fixup is detected.
		 */
		if (!found_corner) {
			FacingType move_dir = moves[leg1_start + leg1_len];
			FacingType turn = Facing_Sub(move_dir, leg1_dir);

			/*
			 * If direction continues unchanged, extend the straight segment.
			 */
			if (move_dir == leg1_dir) {
				leg1_len++;

			/*
			 * If this is a perpendicular turn, begin evaluating a diagonal shortcut.
			 */
			} else if ((turn == FACING_90 || turn == FACING_270) && leg1_dir != FACING_NONE && leg1_dir != TUNNEL && move_dir != TUNNEL) {
				found_corner = true;
				leg2_dir = move_dir;
				leg2_len = 1;
				leg2_start = leg1_start + leg1_len;

			/*
			 * Otherwise this turn cannot be optimized; advance the segment
			 * start and begin tracking a new straight run.
			 */
			} else {
				leg1_start += leg1_len;
				leg1_len = 1;

				/*
				 * Consider starting a new corner to track.
				 * We only try straightening diagonal corners.
				 */
				leg1_dir = (move_dir & 1) ? move_dir : FACING_NONE;
				start_cell = cursor_cell;
			}

			cursor_cell = Next_Cell(cursor_cell, move_dir);

		/*
		 * Fixup evaluation state - continue measuring the candidate
		 * segment while direction remains constant.
		 */
		} else if (moves[leg2_len + leg2_start] == leg2_dir) {
			leg2_len++;

		/*
		 * Candidate segment ended; attempt diagonal shortcut splice.
		 * If successful, restart scanning from the modified position.
		 */
		} else {
			leg1_start += Try_Diagonal_Shortcut(foot, &moves[leg1_start], &heights[leg1_start], leg1_len, leg2_len, start_cell);
			leg1_len = 1;
			found_corner = false;

			/*
			 * Reinitialize traversal state after modification.
			 */
			cursor_cell = ::Adjacent_Cell(start_cell, moves[leg1_start]);
			leg1_dir = moves[leg1_start];
		}
	}

	/*
	 * If loop exited while still evaluating a fixup candidate,
	 * perform one final shortcut attempt on the trailing segment.
	 */
	if (found_corner) {
		Try_Diagonal_Shortcut(foot, &moves[leg1_start], &heights[leg1_start], leg1_len, leg2_len, start_cell);
	}
}


/// <summary>
/// Replaces a corner in the move list with a diagonal run.
/// The diagonal that would cut the corner is tested cell by cell for blockage and threat,
/// and is shortened until it fits or is given up on. Tunnel moves are never cut.
/// </summary>
/// <param name="foot">The object the path belongs to.</param>
/// <param name="moves">The move list, positioned at the start of the first leg.</param>
/// <param name="heights">The cell heights that go with those moves.</param>
/// <param name="initial_first_leg_length">Length of the leg leading into the corner.</param>
/// <param name="initial_second_leg_length">Length of the leg leading out of the corner.</param>
/// <param name="cell">The cell the first leg starts at; advanced past the moves used up.</param>
/// <returns>Returns with the number of moves used up, which the caller adds to its scanning
/// position.</returns>
int AStarClass::Try_Diagonal_Shortcut(FootClass * foot, FacingType * moves, unsigned int * heights, int initial_first_leg_length, int initial_second_leg_length, Cell & cell)
{
	int first_leg_length = initial_first_leg_length;
	int second_leg_length = initial_second_leg_length;
	FacingType first_leg_direction = moves[0];
	FacingType second_leg_direction = moves[first_leg_length];
	FacingType diagonal_direction = FacingType((first_leg_direction + second_leg_direction) >> 1);

	if (diagonal_direction + FACING_45 != second_leg_direction
	&& diagonal_direction + FACING_45 != first_leg_direction) {
		diagonal_direction = FACING_N;
	}

	if (first_leg_direction == TUNNEL || second_leg_direction == TUNNEL) {
		cell = Follow_Path2(cell, first_leg_length + second_leg_length, moves);
		return(first_leg_length + second_leg_length);
	}

	Cell diagonal_start_cell = cell;

	int max_diagonal_length = second_leg_length;
	second_leg_length = first_leg_length < max_diagonal_length ? first_leg_length : max_diagonal_length;
	if (second_leg_length < first_leg_length) {
		diagonal_start_cell = Follow_Path(diagonal_start_cell, first_leg_length - second_leg_length, moves);
	}

	double threat_avoidance = foot->Threat_Avoidance_Value();
	HouseClass * house = foot->House;

	while (second_leg_length > 0) {
		int moves_remaining = second_leg_length * 2;
		bool is_blocked = false;
		Cell scan_cell = Adjacent_Cell(diagonal_start_cell, diagonal_direction);
		int scan_height = heights[first_leg_length + second_leg_length - moves_remaining];
		CellClass * scan_cell_ptr = &Map[scan_cell];

		while (!is_blocked && moves_remaining > 0) {
			is_blocked = foot->Can_Enter_Cell(scan_cell_ptr, diagonal_direction, scan_height) != MOVE_OK
			|| Is_Predicted_Path(scan_cell_ptr)
			|| Map.Cell_Threat(diagonal_start_cell, *house) * threat_avoidance >= 1.0;

			moves_remaining--;

			scan_cell = Adjacent_Cell(scan_cell, diagonal_direction);
			scan_cell_ptr = &Map[scan_cell];

			scan_height = (scan_height - scan_cell_ptr->Height == BRIDGE_CELL_HEIGHT && scan_cell_ptr->IsUnderBridge)
			? scan_cell_ptr->Height + BRIDGE_CELL_HEIGHT
			: scan_cell_ptr->Height;

		}

		if (!is_blocked) {
			FacingType * diagonal_moves = &moves[first_leg_length - second_leg_length];
			for (int move_index = 0; move_index < 2 * second_leg_length; move_index++) {
				diagonal_moves[move_index] = diagonal_direction;
			}

			cell = Follow_Path(cell, first_leg_length - second_leg_length, moves);
			return(first_leg_length - second_leg_length);
		}

		diagonal_start_cell = Adjacent_Cell(diagonal_start_cell, first_leg_direction);
		second_leg_length--;
	}

	cell = Follow_Path2(cell, first_leg_length, moves);
	return(first_leg_length);
}


/***********************************************************************************************
 * Optimize_Moves -- Optimize the move list.                                                   *
 *                                                                                             *
 * INPUT:      char *moves to optimize                                                         *
 *                                                                                             *
 * OUTPUT:     none (list is optimized)                                                        *
 *                                                                                             *
 * WARNINGS:   EMPTY moves are used to hold the place of eliminated                            *
 *             commands. Also, NEVER call this routine with a list that                        *
 *             contains illegal commands. The list MUST be terminated                          *
 *             with a EOL command                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/08/1991  CY : Created.                                                                 *
 *   06/01/1992  JLB : Optimized and commented.                                                *
 *=============================================================================================*/
void AStarClass::Optimize_Moves(PathStruct * path, FootClass * foot)
{
	int max_len = path->Length;

	/*
	**	Account for trailing end of list command, so reduce the maximum
	**	allowed legal commands to reflect this.
	*/
	max_len--;

	Cell cursor_cell = path->Start;
	FacingType * moves = path->Command;
	unsigned int * heights = path->Height;

	int index;
	int scan_index = 0;
	int prev_turn_index = 0;
	int last_turn_index = 0;
	int max_axis;
	int max_axis_extent = 0;
	Cell path_offset(0, 0);
	Cell last_turn_cell(0, 0);
	int max_dev_x = 0;
	int max_dev_y = 0;
	Cell candidate_offset(0, 0);

	/*
	 * Scan the early portion of the move list, looking for a turn pattern
	 * that can be replaced by a straighter segment without increasing risk.
	 */
	while (scan_index < max_len && scan_index < 20) {
		FacingType move = moves[scan_index];
		FacingType step = moves[scan_index];

		if (step == TUNNEL) {

			/*
			 * Tunnels break continuity; reset the straightening state.
			 */
			cursor_cell = Adjacent_Cell(cursor_cell, FACING_N);
			candidate_offset = Cell(0, 0);
			scan_index++;
			prev_turn_index = scan_index;
			max_axis_extent = 0;
			max_dev_x = 0;
			max_dev_y = 0;
			path_offset = Cell(0, 0);
			last_turn_index = scan_index;
			last_turn_cell = Cell(0, 0);
			continue;
		}

		if (move == EMPTY) {
			scan_index++;
			continue;
		}

		Cell new_offset = Adjacent_Cell(path_offset, move);
		Cell new_candidate_offset = Adjacent_Cell(candidate_offset, move);

		/*
		 * Track the envelope of displacement; if it stops expanding, try to
		 * straighten the segment by splicing a new line.
		 */
		if (abs(new_candidate_offset.X) >= max_dev_x && abs(new_candidate_offset.Y) >= max_dev_y) {

			candidate_offset = new_candidate_offset;

			max_dev_x = abs(new_candidate_offset.X);
			max_dev_y = abs(new_candidate_offset.Y);

			max_axis = std::max(abs(new_offset.X), abs(new_offset.Y));

			cursor_cell = Adjacent_Cell(cursor_cell, step);
			if (max_axis_extent < max_axis) {
				max_axis_extent = max_axis;
			} else {
				int splice_index;
				Cell splice_cell = cursor_cell;
				Splice_Path(moves, scan_index, prev_turn_index, splice_index, splice_cell);
				Cell to_vector = cursor_cell - splice_cell;
				Plot_Straight_Line(&moves[splice_index], scan_index - splice_index + 1, splice_cell, to_vector, foot, heights[splice_index], false);
			}

			path_offset = new_offset;
			++scan_index;
		} else {
			if (last_turn_cell == Cell(0, 0)) {
				max_dev_x = 0;
				max_dev_y = 0;
				last_turn_cell = cursor_cell;
				last_turn_index = scan_index;
				candidate_offset = Cell(0, 0);
			} else {
				prev_turn_index = last_turn_index;
				path_offset = last_turn_cell - cursor_cell;
				max_dev_x = 0;
				max_dev_y = 0;
				candidate_offset = Cell(0, 0);
				max_axis_extent = std::max(abs(path_offset.X), abs(path_offset.Y));
				last_turn_cell = cursor_cell;
				last_turn_index = scan_index;
			}
		}
	}

	/*
	 * Final tail cleanup: if the last segment is longer than its straight-line
	 * extent, attempt one more splice and replot.
	 */
	if (last_turn_cell != Cell(0, 0)) {
		Cell diff = cursor_cell - last_turn_cell;
		max_axis = std::max(abs(diff.X), abs(diff.Y));
		if ((scan_index - last_turn_index - 1) > max_axis) {
			scan_index--;
			int splice_index;
			Cell splice_cell = cursor_cell;
			Splice_Path(moves, scan_index, last_turn_index, splice_index, splice_cell);
			Cell to_vector = cursor_cell - splice_cell;
			Plot_Straight_Line(&moves[splice_index], scan_index - splice_index + 1, splice_cell, to_vector, foot, heights[splice_index], true);
		}
	}

	/*
	**	Pack the command list to remove any EMPTY command entries.
	*/
	index = 0;
	int new_len = 0;
	while (moves[index] != END && index < max_len) {
		if (moves[index] != EMPTY) {
			moves[new_len++] = moves[index];
		}
		index++;
	}

	int fill = new_len;
	while (fill < path->Length + 1) {
		moves[fill++] = END;
	}

	path->Length = new_len + 1;
}


/// <summary>
/// Finds the point in a move list where a wandering leg can be straightened.
/// This routine is used by Optimize_Moves to decide how much of a leg's tail is worth
/// throwing away. The index and cell handed back are passed straight to Plot_Straight_Line,
/// which replots that stretch as a direct run.
/// </summary>
/// <param name="moves">The move list to scan.</param>
/// <param name="start_index">Index to begin scanning backwards from.</param>
/// <param name="end_index">Index to stop scanning at.</param>
/// <param name="splice_index">Receives the index the tail should be replaced from.</param>
/// <param name="cell">The cell the scan starts at; receives the cell at the splice point.</param>
void AStarClass::Splice_Path(FacingType * moves, int start_index, int end_index, int & splice_index, Cell & cell)
{
	int max_radius = 0;

	Cell displacement;
	displacement.X = 0;
	displacement.Y = 0;

	int cur_index = start_index;
	Cell base = cell;
	bool found = false;

	while (cur_index >= end_index) {
		if (moves[cur_index] == EMPTY) {
			cur_index--;
		} else {
			FacingType back = Facing_Sub(moves[cur_index], 4);
			displacement = ::Adjacent_Cell(displacement, back);
			base = ::Adjacent_Cell(base, back);
			int abs_y = abs(displacement.Y);
			int abs_x = abs(displacement.X);
			int radius = std::max(abs_x, abs_y);
			if (radius > max_radius) {
				if (found) {
					splice_index = cur_index + 1;
					cell = ::Adjacent_Cell(base, Facing_Sub(back, 4)); /// reverse, then reverse again: recovers the base from before this backward step
					return;
				}
				max_radius = radius;
			} else {
				found = true;
			}
			cur_index--;
		}
	}

	splice_index = end_index;
	cell = base;
	return;
}


/// <summary>
/// Plots a simple two legged route toward a destination.
/// This routine tries to get there with one diagonal run and one straight run, checking
/// every cell along the way for blockage, predicted traffic and threat. Both leg orders are
/// tried. Use this routine as a cheap stand in for the full search where the route is
/// likely to be trivial.
/// </summary>
/// <param name="moves">Buffer that receives the facing commands, padded out with EMPTY.</param>
/// <param name="move_count">The size of the move buffer.</param>
/// <param name="from">The cell the walk starts at.</param>
/// <param name="to">The destination, expressed as an offset from the starting cell.</param>
/// <param name="foot">The object the route is being plotted for.</param>
/// <param name="cell_height">The height the object starts at, so bridges are tracked.</param>
/// <param name="fearless">Should the object walk through threatened cells?</param>
/// <returns>bool; Was a clear route plotted?</returns>
bool AStarClass::Plot_Straight_Line(FacingType * moves, int move_count, Cell const & from, Cell const & to, FootClass * foot, int cell_height, bool fearless)
{
	int tries = 0;

	const int x = to.X;
	const int y = to.Y;

	FacingType first_dir;
	if (to.X < 0) {
		first_dir = to.Y < 0 ? FACING_NW : FACING_SW;
	} else {
		first_dir = to.Y < 0 ? FACING_NE : FACING_SE;
	}

	const int sub_xy = (int)to.X - (int)to.Y;
	const int sum_xy = (int)to.X + (int)to.Y;

	FacingType second_dir;
	if (sub_xy > 0) {
		second_dir = sum_xy > 0 ? FACING_E : FACING_N;
	} else {
		second_dir = sum_xy > 0 ? FACING_S : FACING_W;
	}

	int y_dist = abs(y);
	int x_dist = abs(x);

	int min_dist = std::min(x_dist, y_dist);
	int max_dist = std::max(x_dist, y_dist);

	int first_dist = min_dist;
	int second_dist = max_dist - min_dist;

	double avoidance = foot->Threat_Avoidance_Value();
	int threats = 0;
	HouseClass * house = foot->House;
	bool avoid_threats = avoidance > THREAT_AVOIDANCE_LEAST;

	bool blocked = false;

	while (tries < 2) {

		threats = 0;

		if (first_dist != 0) {
			int height = cell_height;

			blocked = false;
			Cell current = from;
			int count1 = first_dist;
			int count2 = second_dist;

			auto walk_steps = [&](int count, FacingType dir) {
				while (count > 0 && !blocked) {

					current = ::Adjacent_Cell(current, dir);
					CellClass * cellptr = &Map[current];

					if (avoid_threats && Map.Cell_Threat(current, *house) * avoidance >= 0.01) {
						threats++;
					}

					blocked = foot->Can_Enter_Cell(cellptr, dir, height) != MOVE_OK || Is_Predicted_Path(cellptr) || threats > 3 || (!fearless && threats > 0);
					count--;

					int step_height = cellptr->Height;

					if (height - step_height == BRIDGE_CELL_HEIGHT) {
						height = step_height + BRIDGE_CELL_HEIGHT;
						if (cellptr->IsUnderBridge) {
							continue;
						}
					}

					height = step_height;
				}
			};
			walk_steps(count1, first_dir);
			walk_steps(count2, second_dir);
		}

		if (first_dist == 0 || blocked) {
			std::swap(second_dir, first_dir);
			std::swap(second_dist, first_dist);
		} else {
			int i;
			for (i = 0; i < first_dist; i++) {
				moves[i] = first_dir;
			}
			for (i = 0; i < second_dist; i++) {
				moves[first_dist + i] = second_dir;
			}
			for (i = 0; i < move_count - first_dist - second_dist; i++) {
				moves[first_dist + second_dist + i] = EMPTY;
			}
			return(true);
		}
		tries++;
	}
	return(false);
}


/// <summary>
/// Reallocates the per subzone search tables.
/// The hierarchical search keeps a visit stamp and a running cost for every subzone, so
/// these tables have to be rebuilt whenever the map's subzone graph changes size.
/// </summary>
/// <remarks>Call this routine after any zone or subzone rebuild, or the search will index
/// off the end of its tables.</remarks>
void AStarClass::Reset(void)
{
	int j;

	ResetSerial++;
	Invalidate_Hierarchical_Cache();

	for (int i = 0; i < ARRAY_SIZE(HierOnPath); i++) {
		if (HierOnPath[i] != NULL) {
			delete[] HierOnPath[i];
		}
		int * final_ids = new int[Map.SubzoneTrackingEntryCount[i]];
		HierOnPath[i] = final_ids;
		for (j = Map.SubzoneTrackingEntryCount[i] - 1; j >= 0; j--) {
			final_ids[j] = 0;
		}

		HierVisits[i].assign(Map.SubzoneTrackingEntryCount[i], VisitMark{});
	}
}


/// <summary>
/// Finds a coarse route through the map's subzone graph, reusing the corridor from an
/// earlier identical search when the graph has not changed since.
/// After a corridor is found, its tables, path lists and counts are left exactly as Search_Hierarchical
/// would leave them. After a failure no caller reads them, so a remembered failure leaves them alone.
/// </summary>
/// <returns>bool; Was a corridor found at every level?</returns>
bool AStarClass::Find_Path_Hierarchical(Cell const & from, Cell const & to, MZoneType mzone, FootClass const * foot)
{
	HierCacheKey key;
	HierCacheEntry * entry = NULL;
	if (IsHierCacheEnabled && Make_Hier_Cache_Key(from, to, mzone, foot, key)) {
		unsigned int hash = 2166136261u;
		for (unsigned int i = 0; i < sizeof(key) / sizeof(int); i++) {
			hash = (hash ^ (unsigned int)((int const *)&key)[i]) * 16777619u;
		}
		entry = &HierCache[(hash ^ (hash >> 15)) & (HIER_CACHE_SLOTS - 1)];
		HierCacheLookups++;
		if (entry->Generation == HierCacheGeneration && entry->Key == key) {
			HierCacheHits++;
			if (IsHierCacheChecked) {
				return(Check_Hier_Cache_Hit(from, to, mzone, foot, *entry));
			}
			if (entry->Found) {
				Restore_Hier_Cache(*entry);
			}
			return(entry->Found);
		}
	}

	bool found = Search_Hierarchical(from, to, mzone, foot);
	if (entry != NULL) {
		Store_Hier_Cache(*entry, key, found);
	}
	return(found);
}


/// <summary>
/// Builds the cache key for a hierarchical search.
/// A search with banned edges is not remembered because its result depends on more than the key.
/// One for a unit that avoids threats is remembered for as long as its house's threat map stands.
/// </summary>
/// <returns>bool; Can this search be remembered?</returns>
bool AStarClass::Make_Hier_Cache_Key(Cell const & from, Cell const & to, MZoneType mzone, FootClass const * foot, HierCacheKey & key) const
{
	key.ThreatMap = 0;
	key.Avoidance[0] = key.Avoidance[1] = 0;
	if (foot != NULL && foot->Threat_Avoidance_Value() > THREAT_AVOIDANCE_LEAST) {
		double const avoidance = foot->Threat_Avoidance_Value();
		static_assert(sizeof(key.Avoidance) == sizeof(avoidance));
		memcpy(key.Avoidance, &avoidance, sizeof(avoidance));
		key.ThreatMap = foot->House->ThreatMapID;
	}
	for (int level = 0; level < SUBZONE_COUNT; level++) {
		if (!HierBannedEdges[level].empty()) {
			return(false);
		}
	}
	CellSubzoneStruct const & start = Map.CellSubzones[Map.Get_Cell_Zone_Index(from)];
	CellSubzoneStruct const & end = Map.CellSubzones[Map.Get_Cell_Zone_Index(to)];
	for (int level = 0; level < SUBZONE_COUNT; level++) {
		key.Subzones[0][level] = start.SubzoneID[level];
		key.Subzones[1][level] = end.SubzoneID[level];
	}
	key.MZone = mzone;
	return(true);
}


void AStarClass::Store_Hier_Cache(HierCacheEntry & entry, HierCacheKey const & key, bool found) const
{
	entry.Generation = HierCacheGeneration;
	entry.Key = key;
	entry.Found = found;
	if (!found) {
		return;
	}
	for (int level = 0; level < SUBZONE_COUNT; level++) {
		entry.Path[level].assign(HierSubzonePath[level], HierSubzonePath[level] + HierSubzonePathCount[level]);
	}
}


// Writes what Search_Hierarchical writes for a successful search: the path lists and counts, and
// the corridor stamp of every subzone on a path (the start and goal are on it).
void AStarClass::Restore_Hier_Cache(HierCacheEntry const & entry)
{
	for (int level = SUBZONE_COUNT - 1; level >= 0; level--) {
		std::vector<int> const & path = entry.Path[level];
		int * final_ids = HierOnPath[level];
		for (size_t i = 0; i < path.size(); i++) {
			HierSubzonePath[level][i] = path[i];
			final_ids[path[i]] = UniqueID;
		}
		HierSubzonePathCount[level] = (int)path.size();
	}
}


// Restores the remembered corridor under the next search id, runs the real search under the current
// one, and logs any difference in the result, path lists, counts or stamped subzones.
bool AStarClass::Check_Hier_Cache_Hit(Cell const & from, Cell const & to, MZoneType mzone, FootClass const * foot, HierCacheEntry const & entry)
{
	struct Snapshot {
		int Counts[SUBZONE_COUNT];
		std::vector<int> Path[SUBZONE_COUNT];
		std::vector<int> Stamped[SUBZONE_COUNT];
	};

	auto take = [this](Snapshot & snap) {
		for (int level = 0; level < SUBZONE_COUNT; level++) {
			snap.Counts[level] = HierSubzonePathCount[level];
			snap.Path[level].assign(HierSubzonePath[level], HierSubzonePath[level] + HierSubzonePathCount[level]);
			snap.Stamped[level].clear();
			for (int i = 0; i < Map.SubzoneTrackingEntryCount[level]; i++) {
				if (HierOnPath[level][i] == UniqueID) {
					snap.Stamped[level].push_back(i);
				}
			}
		}
	};

	if (!entry.Found) {
		bool const found = Search_Hierarchical(from, to, mzone, foot);
		HierCacheCompared++;
		if (found) {
			HierCacheDifferences++;
			DebugString("AStar cache check: DIFFERENCE for (%d,%d) to (%d,%d) mzone %d, a remembered failure was found\n", from.X, from.Y, to.X, to.Y, (int)mzone);
		}
		return(found);
	}

	int search_id = UniqueID;
	Snapshot restored;
	UniqueID = search_id + 1;
	Restore_Hier_Cache(entry);
	take(restored);
	for (int level = 0; level < SUBZONE_COUNT; level++) {
		for (int subzone : restored.Stamped[level]) {
			HierOnPath[level][subzone] = 0;
		}
	}
	UniqueID = search_id;

	bool found = Search_Hierarchical(from, to, mzone, foot);
	Snapshot searched;
	take(searched);

	HierCacheCompared++;
	bool same = found;
	for (int level = 0; level < SUBZONE_COUNT; level++) {
		same = same && restored.Counts[level] == searched.Counts[level] && restored.Path[level] == searched.Path[level] && restored.Stamped[level] == searched.Stamped[level];
	}
	if (!same) {
		HierCacheDifferences++;
		DebugString("AStar cache check: DIFFERENCE for (%d,%d) to (%d,%d) mzone %d, search found %d\n", from.X, from.Y, to.X, to.Y, (int)mzone, (int)found);
	}
	if ((HierCacheCompared % 5000) == 0) {
		DebugString("AStar cache check: %u lookups, %u hits, %u compared, %u differences\n", HierCacheLookups, HierCacheHits, HierCacheCompared, HierCacheDifferences);
	}
	return(found);
}


/// <summary>
/// Finds a coarse route through the map's subzone graph.
/// This routine searches the subzone connection graph at each level of coarseness in turn,
/// every level confined to the corridor the coarser one came up with. The corridor that
/// falls out of it is what Find_Path_Regular is then restricted to, and that is what keeps
/// long paths affordable.
/// </summary>
/// <param name="mzone">The movement zone that decides which subzones count as passable.</param>
/// <param name="foot">The object being pathed for, consulted for threat avoidance. May be
/// NULL.</param>
/// <returns>bool; Was a corridor found at every level?</returns>
bool AStarClass::Search_Hierarchical(Cell const & from, Cell const & to, MZoneType mzone, FootClass const * foot)
{
	int *pass_table = (int *)MZonePassability[mzone];

	double threat_avoidance = foot != NULL ? foot->Threat_Avoidance_Value() : threat_avoidance = 0.0;

	HouseClass * house = foot != NULL ? foot->House : NULL;

	bool avoid_threats = threat_avoidance > THREAT_AVOIDANCE_LEAST;

	for (int subzone_level = SUBZONE_COARSE; subzone_level >= SUBZONE_FINE; subzone_level--) {
		HierQueue->Clear();
		HierNodePool.clear();

		CellSubzoneStruct & start_cell_subzones = Map.CellSubzones[Map.Get_Cell_Zone_Index(from)];
		int start_subzone = start_cell_subzones.SubzoneID[subzone_level];
		CellSubzoneStruct & end_cell_subzones = Map.CellSubzones[Map.Get_Cell_Zone_Index(to)];
		int end_subzone = end_cell_subzones.SubzoneID[subzone_level];

		bool is_coarse = subzone_level == SUBZONE_COARSE;
		int * coarser_final_ids;
		if (!is_coarse) {
			coarser_final_ids = HierOnPath[subzone_level + 1];
		} else {
			coarser_final_ids = NULL;
		}

		int * final_ids = HierOnPath[subzone_level];
		std::vector<VisitMark> & visits = HierVisits[subzone_level];
		final_ids[start_subzone] = UniqueID;
		final_ids[end_subzone] = UniqueID;

		if (start_subzone == end_subzone) {
			HierSubzonePath[subzone_level][0] = start_subzone;
			HierSubzonePathCount[subzone_level] = 1;
		} else {
			AStarHierarchicalNode start_node;
			start_node.ParentIndex = -1;
			start_node.SubzoneID = start_subzone;
			start_node.Depth = 0;

			HierNodePool.push_back(start_node);
			HierQueue->Insert(OpenNode{0, 0.0f});
			visits[start_subzone] = VisitMark{UniqueID, 0.0f};

			std::optional<OpenNode> best_node = HierQueue->Extract_Min();
			bool no_banned_edges = HierBannedEdges[subzone_level].empty();

			while (best_node) {
				AStarHierarchicalNode const from_node = HierNodePool[best_node->NodeIndex];
				int from_subzone = from_node.SubzoneID;
				if (from_subzone == end_subzone) {
					break;
				}

				// The subzone was expanded at a lower score since, so this entry can reach nothing cheaper.
				if (visits[from_subzone].Cost < best_node->Score) {
					best_node = HierQueue->Extract_Min();
					continue;
				}

				SubzoneConnectionStruct * connection = &Map.SubzoneTracking[subzone_level][from_subzone].Connections[0];

				int conn_count = Map.SubzoneTracking[subzone_level][from_subzone].Connections.Count();
				for (int conn_idx = 0; conn_idx < conn_count; conn_idx++) {
					int to_subzone = connection[conn_idx].SubzoneID;
					VisitMark & visit = visits[to_subzone];
					// No link has a price below zero, so the way back to a subzone this cheap is settled.
					if (visit.Stamp == UniqueID && visit.Cost <= best_node->Score) {
						continue;
					}
					PassabilityType passability = Map.SubzoneTracking[subzone_level][to_subzone].Passability;
					int to_coarser_subzone = Map.SubzoneTracking[subzone_level][to_subzone].ParentSubzoneID;
					if (pass_table[passability] != TRAVERSAL_PASSABLE || !(is_coarse || coarser_final_ids[to_coarser_subzone] == UniqueID || passability == PASSABLE_CRUSH)) {
						continue;
					}

					bool is_cross_block = connection[conn_idx].IsCrossBlock;
					int threat = 0;
					if (avoid_threats) {
						threat = Map.Region_Threat(house, subzone_level, from_subzone, to_subzone) * threat_avoidance;
					}

					double extra_score = is_cross_block ? 0.001 : 0.0;

					static const float _passability_scores[PASSABLE_COUNT] = {1.0, 0.0, 0.0, 1.0, 1.0, 0.0, 1.0, 1.0};
					float score = _passability_scores[passability] + best_node->Score + (double)threat + extra_score;

					if (visit.Stamp != UniqueID || visit.Cost > score) {
						if (no_banned_edges || !Subzone_Edge_Banned(from_subzone, to_subzone, subzone_level)) {
							AStarHierarchicalNode new_node;
							new_node.ParentIndex = best_node->NodeIndex;
							new_node.SubzoneID = to_subzone;
							new_node.Depth = from_node.Depth + 1;
							HierQueue->Insert(OpenNode{(int)HierNodePool.size(), score});
							HierNodePool.push_back(new_node);
							visit = VisitMark{UniqueID, score};
						}
					}
				}
				best_node = HierQueue->Extract_Min();
			}

			if (!best_node) {
				return(false);
			}

			/*
			 * The chain is written into a list of a fixed length at whatever length the
			 * block search settled on. Giving up on a corridor too long to record leaves
			 * the caller to search the map unrestricted. Writing it out would run over the
			 * lists for the coarser block sizes behind this one.
			 */
			if (HierNodePool[best_node->NodeIndex].Depth + 1 > ARRAY_SIZE(HierSubzonePath[subzone_level])) {
				return(false);
			}

			int trace = best_node->NodeIndex;
			while (HierNodePool[trace].ParentIndex != -1) {
				final_ids[HierNodePool[trace].SubzoneID] = UniqueID;
				trace = HierNodePool[trace].ParentIndex;
			}

			int tail_node = best_node->NodeIndex;
			int path_count = HierNodePool[tail_node].Depth + 1;
			HierSubzonePathCount[subzone_level] = path_count;
			path_count--;
			while (path_count > 0) {
				HierSubzonePath[subzone_level][path_count] = HierNodePool[tail_node].SubzoneID;
				tail_node = HierNodePool[tail_node].ParentIndex;
				path_count--;
			}

			HierSubzonePath[subzone_level][0] = HierNodePool[tail_node].SubzoneID;
		}
	}
	return(true);
}


/// <summary>
/// Finds a path between two cells for the specified object.
/// This is the way into the pathfinder. A hierarchical subzone search runs first to narrow
/// the search down to a corridor, then the regular cell level search walks it. Should the
/// regular search fail, the corridor links it choked on are banned and the pair is retried
/// before the request is given up on.
/// </summary>
/// <param name="moves">Buffer that receives the facing commands making up the path.</param>
/// <param name="max_loops">The most cells the search may expand, or -1 to leave it to the
/// pathfinder and allow retries.</param>
/// <param name="mzone">The movement zone to path within, or MZONE_NONE to use the object's
/// own.</param>
/// <param name="avoidance">How hard the path should try to dodge other moving objects.</param>
/// <returns>Returns with a pointer to the path found, or NULL if there is no route.</returns>
PathStruct * AStarClass::Find_Path(Cell const & from, Cell const & to, FootClass * foot, FacingType * moves, int max_loops, MZoneType mzone, ObstacleAvoidanceType avoidance)
{
	PathFailKey key;
	if (!Make_Fail_Key(from, to, foot, max_loops, mzone, avoidance, key)) {
		return(Search_Path(from, to, foot, moves, max_loops, mzone, avoidance));
	}

	unsigned const generation = HierCacheGeneration;
	if (PathFailEntry const * entry = FailCache->Find(key, generation)) {
		bool const closure = Is_Fail_Closure_Valid(*entry, foot);
		if (closure || (entry->HasExact && Is_Fail_Entry_Valid(*entry, foot))) {
			FailHits++;
			Perf_Count(PERF_COUNT_PATH_FAIL_HITS);
			if (closure) {
				FailClosureHits++;
			}
			if (IsFailCacheChecked) {
				return(Check_Fail_Hit(*entry, closure, from, to, foot, moves, max_loops, mzone, avoidance));
			}
			Replay_Fail_Logs(*entry, foot);
			return(NULL);
		}
		FailCache->Erase(key);
	}

	// A request is recorded when it fails a second time.
	bool const record = FailCache->Seen_Failure(key, generation);
	if (record) {
		FailCache->Begin_Record(key, generation);
		if (key.Flags & PATHFAIL_KEY_AVOIDS_THREATS) {
			FailCache->Drop_Exact();
		}
		Recorder = FailCache;
		RecordSpeed = foot->TClass->Speed;
	}

	PathStruct * path = Search_Path(from, to, foot, moves, max_loops, mzone, avoidance);

	if (!record) {
		if (path == NULL) {
			FailCache->Note_Failure(key, generation);
		} else {
			FailCache->Forget_Failure(key);
		}
		return(path);
	}

	bool const intact = Recorder != NULL;
	Recorder = NULL;
	FailCache->Forget_Failure(key);
	if (intact && path == NULL) {
		std::vector<PathFailBlock> blocks;
		std::vector<std::pair<int, unsigned>> terrain;
		bool through_occupied;
		if (Compute_Fail_Closure(from, to, foot, blocks, terrain, through_occupied)) {
			FailCache->Set_Closure(std::move(terrain), std::move(blocks));
		}
		for (unsigned char line : LogEvents) {
			FailCache->Note_Log(line);
		}
		FailCache->Set_Context(LogContext);
		if (FailCache->Finish_Record(true)) {
			FailRecords++;
			if (IsFailCacheChecked) {
				DebugString("PATHFAIL record: %s (%d,%d) to (%d,%d), %d cells held in all, %u generation\n", foot->TClass->Name(), from.X, from.Y, to.X, to.Y, FailCache->Total_Cells(), generation);
			}
			Perf_Count(PERF_COUNT_PATH_FAIL_RECORDS);
		}
	} else {
		FailCache->Abort_Record();
	}
	return(path);
}


/// <summary>
/// Runs the search itself, with no cache in front of it.
/// </summary>
PathStruct * AStarClass::Search_Path(Cell const & from, Cell const & to, FootClass * foot, FacingType * moves, int max_loops, MZoneType mzone, ObstacleAvoidanceType avoidance)
{
	int i;

	LogEvents.clear();
	IsHSEnabled = true;

	Clear();

	for (i = 0; i < ARRAY_SIZE(HierBannedEdges); i++) {
		HierBannedEdges[i].clear();
	}

	Avoidance = avoidance;

	CellClass * from_ptr = &Map[from];
	CellClass * to_ptr = &Map[to];

	int from_zone = Map.Get_Cell_Zone(from, mzone != MZONE_NONE ? mzone : foot->TClass->MZone, foot->IsOnBridge);
	int to_zone = Map.Get_Cell_Zone(to,  mzone != MZONE_NONE ? mzone : foot->TClass->MZone, Map[to].IsUnderBridge);

	Cell hs_from = Map.Get_Bridge_Zone_Connection_Cell(from_ptr, foot->IsOnBridge);
	Cell hs_to = Map.Get_Bridge_Zone_Connection_Cell(to_ptr, to_ptr->IsUnderBridge);

	MZoneType move_zone = mzone != MZONE_NONE ? mzone : foot->TClass->MZone;

	if (foot->RTTI == RTTI_INFANTRY) {
		if (((InfantryClass *)foot)->Class->IsJumpJet) {
			move_zone = MZONE_INFANTRY;
		}
	}

	bool with_hs;
	if (foot->TClass->IsTrain) {
		/// Hierarchical search doesn't work on trains
		with_hs = false;
	} else if (!foot->IsLocked || foot->Is_Allowed_To_Leave_Map()) {
		/// Hierarchical search requires foot to be in the map and not allowed to leave it
		with_hs = false;
	} else if (!Map.In_Local_Radar(hs_from) || !Map.In_Local_Radar(hs_to)) {
		/// Hierarchical search isn't possible if cells are not inside the playable map
		with_hs = false;
	} else {
		with_hs = true;
	}

	LogContext[0] = hs_from.X;
	LogContext[1] = hs_from.Y;
	LogContext[2] = hs_to.X;
	LogContext[3] = hs_to.Y;
	LogContext[4] = from_zone;
	LogContext[5] = to_zone;

	if (from_zone != to_zone) {
		if (with_hs) {
			/// Hierarchical search requires the from and to zones to match
			return(NULL);
		}
	}

	if (with_hs) {
		if (!Find_Path_Hierarchical(hs_from, hs_to, move_zone, foot)) {
#ifdef _DEBUG
			DebugString("Hierarchical findpath failure: (%d,%d) to (%d, %d)\n", hs_from.X, hs_from.Y, hs_to.X, hs_to.Y);
#endif
			with_hs = false;
		}
	}

	PathStruct * path = NULL;

	i = 0;
	int tries = (max_loops == -1) ? 5 : 1;
	bool corridor_exhausted = false;

	while (true) {

		if (!with_hs) {
			Log_No_Hierarchy(hs_from, hs_to);
		}

		path = with_hs ? Find_Path_Regular(from, to, foot, moves, max_loops, true) : Find_Path_Unconfined(from, to, foot, moves, max_loops);
		if (path != NULL) {
			break;
		}

		/// Regular failed, if HS isn't enabled bail
		if (!with_hs) {
			break;
		}

		int dy = abs(from.Y - to.Y);
		int dx = abs(from.X - to.X);
		if (dx <= dy) {
			dx = dy;
		}

		if (dx > 1) {
			Log_Regular_Failure(hs_from, hs_to, foot, from_zone, to_zone);
		}

		i++;

		Ban_Blocked_Subzone_Edges(foot);
		Clear();

		with_hs = IsHSEnabled ? true : false;

		if (i >= tries) {
			corridor_exhausted = true;
			break;
		}

		if (with_hs) {
			if (!Find_Path_Hierarchical(hs_from, hs_to, move_zone, foot)) {
				corridor_exhausted = true;
				break;
			}
		}

	}

	/*
	**	OpenYR only: gamemd gives up here. With PathUnrestrictedFallback the cell search runs once more
	**	with no corridor, so a unit whose corridor crosses a blocked link still finds its way.
	*/
	if (path == NULL && corridor_exhausted && Rule->PathUnrestrictedFallback) {
		Clear();
		path = Find_Path_Unconfined(from, to, foot, moves, max_loops);
	}

	return(path);
}


/// <summary>
/// Bans the subzone links that the regular search could not walk.
/// This routine is called after a regular search failure. The cell the search got furthest
/// to along the corridor is examined at every subzone level, and whichever links out of it
/// turned out to be unwalkable are banned so that the next attempt routes elsewhere.
/// </summary>
/// <param name="foot">The object the reachability test should be made for.</param>
void AStarClass::Ban_Blocked_Subzone_Edges(FootClass const * foot)
{
	CellSubzoneStruct & subzone = Map.CellSubzones[Map.Get_Cell_Zone_Index(HierLastNodeCell)];

	for (int subzone_level = 0; subzone_level < SUBZONE_COUNT; subzone_level++) {
		int from_subzone = subzone.SubzoneID[subzone_level];
		DynamicVectorClass<int> to_subzones;
		to_subzones.Clear();

		if (Map.Build_Reachable_Subzones(&Map[HierLastNodeCell], subzone_level, to_subzones, foot)) {
			CellSubzoneStruct & last_subzone = Map.CellSubzones[Map.Get_Cell_Zone_Index(HierLastNodeCell)];
			int subzone_id = last_subzone.SubzoneID[subzone_level];
			Ban_Neighborhood_Subzone_Edges(subzone_id, subzone_level);
			continue;
		}

		for (int j = to_subzones.Count() - 1; j >= 0; j--) {
			Ban_Subzone_Edge(from_subzone, to_subzones[j], subzone_level);
		}
	}
}


/// <summary>
/// Has this subzone link been banned?
/// The hierarchical search consults this routine before expanding a link, so that a corridor
/// the regular search has already failed on is not offered up a second time.
/// </summary>
/// <param name="subzone_level">The coarseness level the link belongs to.</param>
/// <returns>bool; Is the link banned?</returns>
bool AStarClass::Subzone_Edge_Banned(int subzone1, int subzone2, int subzone_level)
{
	if (subzone2 < subzone1) {
		std::swap(subzone1, subzone2);
	}
	return(HierBannedEdges[subzone_level].contains(std::pair<int, int>(subzone1, subzone2)));
}


/// <summary>
/// Adds a subzone link to the banned list.
/// This routine is used by the retry logic to keep the hierarchical search from proposing a
/// corridor that the regular search has already proven it cannot walk.
/// </summary>
/// <param name="subzone_level">The coarseness level the link belongs to.</param>
void AStarClass::Ban_Subzone_Edge(int subzone1, int subzone2, int subzone_level)
{
	if (subzone1 != subzone2) {
		if (subzone2 < subzone1) {
			std::swap(subzone2, subzone1);
		}
		HierBannedEdges[subzone_level].insert(std::pair<int, int>(subzone1, subzone2));
	}
}


/// <summary>
/// Bans the corridor links around a subzone that proved impassable.
/// This routine is used when the regular search stalls inside a subzone rather than at a
/// link between two of them. The neighboring links are banned as well, so that the retry is
/// pushed onto a genuinely different route. Where no alternative is left, the hierarchical
/// search is switched off for the rest of the request.
/// </summary>
/// <param name="subzone">The subzone the search became stuck in.</param>
/// <param name="subzone_level">The coarseness level to work at.</param>
void AStarClass::Ban_Neighborhood_Subzone_Edges(int subzone, int subzone_level)
{
	int i;
	int j;

	int path_count = HierSubzonePathCount[subzone_level];
	if (path_count <= 1) {
		IsHSEnabled = false;
		return;
	}

	int path_index = -1;
	for (i = 0; i < path_count; i++) {
		if (HierSubzonePath[subzone_level][i] == subzone) {
			path_index = i;
			break;
		}
	}

	if (path_index == -1) {
		IsHSEnabled = false;
	} else {
		int path_node;
		int path_neighbor;
		if (path_index == path_count - 1) {
			path_node = HierSubzonePath[subzone_level][path_index];
			path_neighbor = HierSubzonePath[subzone_level][path_index - 1];
		} else {
			path_node = HierSubzonePath[subzone_level][path_index + 1];
			path_neighbor = HierSubzonePath[subzone_level][path_index];
		}

		Ban_Subzone_Edge(path_node, path_neighbor, subzone_level);

		DynamicVectorClass<SubzoneConnectionStruct> & node_conn = Map.SubzoneTracking[subzone_level][path_node].Connections;
		DynamicVectorClass<SubzoneConnectionStruct> & neighbor_conn = Map.SubzoneTracking[subzone_level][path_neighbor].Connections;

		for (j = node_conn.Count() - 1; j >= 0; j--) {
			int common_subzone = node_conn[j].SubzoneID;
			if (common_subzone != path_neighbor) {
				for (i = neighbor_conn.Count() - 1; i >= 0; i--) {
					if (neighbor_conn[i].SubzoneID == common_subzone) {
						Ban_Subzone_Edge(path_neighbor, common_subzone, subzone_level);
					}
				}
			}
		}
	}
}


/// <summary>
/// Determines how far an object would have to walk between two cells.
/// This routine runs the hierarchical subzone search alone and measures the corridor it
/// comes up with, which is a good deal cheaper than building a real path. Use it where the
/// caller only needs to compare distances, or to learn whether the destination can be
/// reached at all.
/// </summary>
/// <param name="foot">The object that would do the walking. May be NULL.</param>
/// <param name="from_bridge">Is the starting cell on a bridge deck?</param>
/// <param name="to_bridge">Is the destination cell on a bridge deck?</param>
/// <param name="mzone">The movement zone to test with, or MZONE_NONE to use the object's
/// own.</param>
/// <returns>Returns with the estimated walking distance in cells. If there is no route,
/// INT_MAX is returned.</returns>
int AStarClass::Test_Cell_Walk(Cell const & from, Cell const & to, FootClass const * foot, bool from_bridge, bool to_bridge, MZoneType mzone)
{
	IsHSEnabled = true;
	Clear();

	for (int i = 0; i < ARRAY_SIZE(HierBannedEdges); i++) {
		HierBannedEdges[i].clear();
	}

	CellClass * from_ptr = &Map[from];
	CellClass * to_ptr = &Map[to];

	Cell hs_from = Map.Get_Bridge_Zone_Connection_Cell(from_ptr, from_bridge);
	Cell hs_to = Map.Get_Bridge_Zone_Connection_Cell(to_ptr, to_bridge);

	if (mzone == MZONE_NONE) {
		if (foot) {
			mzone = foot->TClass->MZone;
		} else {
			mzone = MZONE_NORMAL;
		}
	}

	if (Find_Path_Hierarchical(hs_from, hs_to, mzone, foot)) {
		int radius = std::max(abs(from.X - to.X), abs(from.Y - to.Y));	// The Chebyshev distance between the cells
		int node_count = HierSubzonePathCount[SUBZONE_FINE];		/// Number of nodes in the finest level path graph
		int distance = 2 * node_count - 2;							/// Number of edges between these nodes

		bool add_bridge_dist = true;
		if (to_bridge && from_bridge) {
			int to_conn = Map.Zone_Connection_Index(to, 3, 0);
			int from_conn = Map.Zone_Connection_Index(from, 3, 0);
			if (to_conn == from_conn && to_conn != -1) {
				add_bridge_dist = false;
			}
		}

		if (add_bridge_dist) {
			if (to_bridge) {
				Cell bridge_end = CELL_NONE;
				if (node_count >= 4) {
					bridge_end = Map.Find_Bridge_End_Cell_For_Subzone(to, SUBZONE_FINE, HierSubzonePath[SUBZONE_FINE][node_count - 2]);
				}
				if (node_count < 4 || bridge_end == CELL_NONE) {
					bridge_end = Map.Find_Bridge_End_Cell_For_Subzone(to, SUBZONE_FINE, HierSubzonePath[SUBZONE_FINE][node_count - 1]);
				}
				if (bridge_end == CELL_NONE) {
					bridge_end = hs_to;
				}
				if (bridge_end != CELL_NONE) {
					distance += std::max(abs(to.X - bridge_end.X), abs(to.Y - bridge_end.Y));
				}
			}

			if (from_bridge) {
				Cell bridge_end = CELL_NONE;
				if (node_count >= 4) {
					bridge_end = Map.Find_Bridge_End_Cell_For_Subzone(from, 0, HierSubzonePath[SUBZONE_FINE][1]);
				}
				if (node_count < 4 || bridge_end == CELL_NONE) {
					bridge_end = Map.Find_Bridge_End_Cell_For_Subzone(from, 0, HierSubzonePath[SUBZONE_FINE][0]);
				}
				if (bridge_end == CELL_NONE) {
					bridge_end = hs_from;
				}
				if (bridge_end != CELL_NONE) {
					distance += std::max(abs(from.X - bridge_end.X), abs(from.Y - bridge_end.Y));
				}
			}

			if (distance > radius) {
				return(distance);
			}
		}

		return(radius);
	}
	return(INT_MAX);
}


// What a search reads of a cell, split as pathfail.h describes. `speed` is the mover's speed type.
static PathCellState Read_Path_Cell_State(CellClass const * cell, int speed)
{
	PathCellState state;
	uint64_t special = Path_Cell_Has_Wall_Or_Crate(cell) ? (uint64_t)((cell->Overlay + 1) & 0xFFFF) : 0;

	state.Dirty = Path_Cell_Is_Dynamic(cell);
	state.Adjacent = cell->AdjacentObjectCount != 0;

	uint64_t sig = 0;
	sig |= (Ground[cell->Land_Type()].Cost[speed] == 0) ? 1u : 0u;
	sig |= (uint64_t)(cell->IsUnderBridge ? 1 : 0) << 1;
	sig |= (uint64_t)(cell->IsBridgeTraversable ? 1 : 0) << 2;
	sig |= (uint64_t)(cell->IsBridgeEastWest ? 1 : 0) << 3;
	sig |= (uint64_t)(unsigned char)cell->Height << 8;
	sig |= (uint64_t)(unsigned char)cell->Ramp << 16;
	sig |= (uint64_t)(unsigned short)cell->Tube << 24;
	sig |= (uint64_t)((unsigned)cell->Passability & 0xFF) << 40;
	sig |= special << 48;
	state.Sig = sig;
	return(state);
}


// Notes a cell the recorded search read and returns whether its verdict reads the objects in it.
bool AStarClass::Note_Search_Cell(int slot, CellClass const * cell)
{
	if (Recorder == NULL) {
		return(false);
	}
	if (slot < 0 || slot >= MAP_CELL_TOTAL) {
		Abort_Fail_Record();
		return(false);
	}
	return(Recorder->Note_Cell(slot, [&]() { return Read_Path_Cell_State(cell, RecordSpeed); }).Dirty);
}


void AStarClass::Abort_Fail_Record(void)
{
	Recorder = NULL;
}


void AStarClass::Note_Reachable_Start(FootClass const * foot, CellClass const * cell)
{
	if (Recorder == NULL) {
		return;
	}
	int const slot = MAP_CELL_W * cell->CellID.Y + cell->CellID.X;
	if (slot < 0 || slot >= MAP_CELL_TOTAL || Map.Array[slot] != cell) {
		Abort_Fail_Record();
		return;
	}
	Note_Search_Cell(slot, cell);
}


void AStarClass::Note_Reachable_Probe(FootClass const * foot, CellClass const * cell, FacingType facing, int height, MoveType move)
{
	if (Recorder == NULL) {
		return;
	}
	int const slot = MAP_CELL_W * cell->CellID.Y + cell->CellID.X;
	if (slot < 0 || slot >= MAP_CELL_TOTAL || Map.Array[slot] != cell) {
		Abort_Fail_Record();
		return;
	}
	if (Note_Search_Cell(slot, cell)) {
		PathFailProbe probe;
		probe.Neighbor = slot;
		probe.From = -1;
		probe.Height = height;
		probe.Face = (signed char)facing;
		probe.Move = (signed char)move;
		probe.Kind = PATHFAIL_PROBE_REACHABLE;
		Recorder->Note_Probe(probe);
	}
}


// Does the mover's test of an empty cell read the terrain and the flags of Fail_Mover_Flags alone? It does
// for ground movers, except trains, tunnellers and units restricted to a land type.
bool AStarClass::Is_Terrain_Mover(FootClass const * foot)
{
	if (foot->RTTI != RTTI_UNIT && foot->RTTI != RTTI_INFANTRY) {
		return(false);
	}
	if (foot->TClass->IsTrain || dynamic_cast<TunnelLocomotionClass const *>(foot->Locomotion.get()) != NULL) {
		return(false);
	}
	return(foot->RTTI != RTTI_UNIT || ((UnitClass const *)foot)->Class->MovementRestrictedTo == LAND_NONE);
}


int AStarClass::Fail_Mover_Flags(FootClass const * foot)
{
	return((foot->IsLocked ? 2 : 0) | (foot->Is_Allowed_To_Leave_Map() ? 4 : 0) | (foot->IsTethered ? 8 : 0) | (ScenarioInit ? 16 : 0));
}


// The number of a cell and level a mover can stand on, below 2 * MAP_CELL_TOTAL.
int AStarClass::Fail_State(int slot, CellClass const * cell, int height)
{
	return(2 * slot + (height != cell->Height ? 1 : 0));
}


// Builds the key of a request the failure cache may hold. Only terrain movers on the main pathfinder
// qualify. A unit that avoids threats is marked in the key, because its zone corridor follows the threat
// map and only the closure proof holds for it.
bool AStarClass::Make_Fail_Key(Cell const & from, Cell const & to, FootClass const * foot, int max_loops, MZoneType mzone, ObstacleAvoidanceType avoidance, PathFailKey & key) const
{
	if (!IsFailCacheEnabled || this != &Search || FailCache == NULL || Recorder != NULL) {
		return(false);
	}
	if (max_loops != -1 || mzone != MZONE_NONE || avoidance != AVOIDANCE_NONE || PredictedPathCount != 0) {
		return(false);
	}
	if (!Is_Terrain_Mover(foot)) {
		return(false);
	}

	key.FromX = from.X;
	key.FromY = from.Y;
	key.ToX = to.X;
	key.ToY = to.Y;
	key.Type = (uintptr_t)foot->TClass;
	key.Rtti = foot->RTTI;
	key.Flags = Fail_Mover_Flags(foot) | (foot->IsOnBridge ? 1 : 0) | (Rule->PathUnrestrictedFallback ? 32 : 0)
		| (foot->Threat_Avoidance_Value() > THREAT_AVOIDANCE_LEAST ? PATHFAIL_KEY_AVOIDS_THREATS : 0);
	return(true);
}


bool AStarClass::Is_Fail_Entry_Valid(PathFailEntry const & entry, FootClass * foot)
{
	Avoidance = AVOIDANCE_NONE;
	Forget_Chains();
	int const speed = foot->TClass->Speed;
	int why = 0;
	bool const valid = (PathFailCache::Is_Valid(entry,
		[speed](int slot) {
			CellClass const * cell = Map.Array[slot];
			if (cell == NULL) {
				PathCellState gone;
				gone.Sig = ~(uint64_t)0;
				return(gone);
			}
			return(Read_Path_Cell_State(cell, speed));
		},
		[this, foot](PathFailProbe const & probe) { return(Replay_Fail_Probe(probe, foot)); }, &why));
	if (!valid && IsFailCacheChecked) {
		DebugString("PATHFAIL entry dropped for %s (%d,%d): reason %d, %d cells\n", foot->TClass->Name(), entry.Key.FromX, entry.Key.FromY, why, (int)entry.Cells.size());
	}
	return(valid);
}


// Asks the mover's cell entry test again, as the recorded search did, and prices the step again.
bool AStarClass::Replay_Fail_Probe(PathFailProbe const & probe, FootClass * foot)
{
	CellClass ** neighbor_slot = &Map.Array[probe.Neighbor];
	CellClass * neighbor = *neighbor_slot;
	if (neighbor == NULL) {
		return(false);
	}
	FacingType const face = (FacingType)probe.Face;
	if (probe.Kind == PATHFAIL_PROBE_REACHABLE) {
		return(foot->Can_Enter_Cell(neighbor, face, probe.Height, NULL, true) == (MoveType)probe.Move);
	}

	CellClass ** from_slot = &Map.Array[probe.From];
	MoveType const move = foot->Can_Enter_Cell(neighbor, face, probe.Height, *from_slot, UseLocomotorEnterCheck);
	if (move != (MoveType)probe.Move) {
		return(false);
	}
	if (face == TUNNEL) {
		return(true);
	}
	bool const base_level = !neighbor->IsUnderBridge || abs(probe.Height - neighbor->Height) <= 1;
	float const cost = Step_Cost(from_slot, neighbor_slot, !base_level, move, foot, face);
	return(memcmp(&cost, &probe.Cost, sizeof(cost)) == 0);
}


// The log gets the first line of a repeated search and then one in every REPEAT_LOG_INTERVAL.
static bool Is_Repeat_Logged(unsigned count)
{
	unsigned const REPEAT_LOG_INTERVAL = 1000;
	return(count == 1 || count % REPEAT_LOG_INTERVAL == 0);
}


static void Print_No_Hierarchy(int from_x, int from_y, int to_x, int to_y)
{
	// A soldier that stands on the cell it is sent to (a garrison structure's own cell) searches again each time its Capture mission sets
	// the destination, as gamemd does.
	if (from_x == to_x && from_y == to_y) {
		if (!Is_Repeat_Logged(++_RepeatedNoHierarchy[from_y * 65536 + from_x])) {
			return;
		}
	}
	DebugString("Warning.  A* without HS: (%d,%d) to (%d, %d)\n", from_x, from_y, to_x, to_y);
}


static void Print_Regular_Failure(int const (& context)[6], FootClass const * foot)
{
	// A soldier that a team script sent into a structure it cannot reach searches again on every frame, as gamemd does
	// (FootClass::Retry_Structure_Entry). Eight of them fill the log's 64 MB in half an hour of game time.
	unsigned __int64 key = 0;
	for (int index = 0; index < 4; index++) {
		key = key << 16 | static_cast<unsigned short>(context[index]);
	}
	if (!Is_Repeat_Logged(++_RepeatedFailures[key])) {
		return;
	}
	DebugString("Regular findpath failure: (%d,%d) to (%d, %d) %s %s %s zones %d %d\n", context[0], context[1], context[2], context[3], foot->TClass->Name(), (char const *)foot->House->IniName, MissionClass::Mission_Name(foot->Get_Mission()), context[4], context[5]);
}


void AStarClass::Log_No_Hierarchy(Cell const & hs_from, Cell const & hs_to)
{
	LogEvents.push_back(PATHFAIL_LOG_NO_HS);
	if (!IsQuiet) {
		Print_No_Hierarchy(hs_from.X, hs_from.Y, hs_to.X, hs_to.Y);
	}
}


void AStarClass::Log_Regular_Failure(Cell const & hs_from, Cell const & hs_to, FootClass const * foot, int from_zone, int to_zone)
{
	LogEvents.push_back(PATHFAIL_LOG_REGULAR);
	if (!IsQuiet) {
		int const context[6] = {hs_from.X, hs_from.Y, hs_to.X, hs_to.Y, from_zone, to_zone};
		Print_Regular_Failure(context, foot);
	}
}


// Writes the log lines the skipped search would have written.
void AStarClass::Replay_Fail_Logs(PathFailEntry const & entry, FootClass const * foot) const
{
	if (IsQuiet) {
		return;
	}
	for (unsigned char line : entry.Logs) {
		if (line == PATHFAIL_LOG_NO_HS) {
			Print_No_Hierarchy(entry.Context[0], entry.Context[1], entry.Context[2], entry.Context[3]);
		} else {
			Print_Regular_Failure(entry.Context, foot);
		}
	}
}


// Runs the real search beside a hit and logs any difference: a path found, a random number drawn,
// or log lines other than the recorded ones.
PathStruct * AStarClass::Check_Fail_Hit(PathFailEntry const & entry, bool closure, Cell const & from, Cell const & to, FootClass * foot, FacingType * moves, int max_loops, MZoneType mzone, ObstacleAvoidanceType avoidance)
{
	Random2Class const random_before = Scen->RandomNumber;
	PathStruct * path = Search_Path(from, to, foot, moves, max_loops, mzone, avoidance);
	bool const same_random = memcmp(&random_before, &Scen->RandomNumber, sizeof(random_before)) == 0;
	if (closure && path == NULL && same_random && LogEvents != entry.Logs) {
		FailLogDifferences++;
	}
	if (path != NULL || !same_random || (!closure && LogEvents != entry.Logs)) {
		FailDifferences++;
		DebugString("PATHFAIL CHECK DIFFERENCE for %s (%d,%d) to (%d,%d): search found %d, random state same %d, log lines same %d\n", foot->TClass->Name(), from.X, from.Y, to.X, to.Y, path != NULL ? 1 : 0, same_random ? 1 : 0, LogEvents == entry.Logs ? 1 : 0);
	}
	Count_Fail_Compared();
	return(path);
}


void AStarClass::Count_Fail_Compared(void)
{
	if ((++FailCompared % 100) == 0) {
		DebugString("PATHFAIL CHECK: %u hits (%u by closure), %u by a shared proof, %u compared, %u differences, %u log line differences, %u records\n", FailHits, FailClosureHits, FailSharedHits, FailCompared, FailDifferences, FailLogDifferences, FailRecords);
	}
}


int AStarClass::Terrain_Block(int slot)
{
	return((slot / MAP_CELL_W / 8) * TERRAIN_BLOCKS_WIDE + (slot % MAP_CELL_W) / 8);
}


void AStarClass::Note_Terrain_Change(Cell const & cell, unsigned speeds)
{
	int bumped[4];
	int count = 0;
	for (int corner = 0; corner < 4; corner++) {
		int const x = std::clamp(cell.X + ((corner & 1) ? 2 : -2), 0, MAP_CELL_W - 1);
		int const y = std::clamp(cell.Y + ((corner & 2) ? 2 : -2), 0, MAP_CELL_H - 1);
		int const block = Terrain_Block(MAP_CELL_W * y + x);
		bool seen = false;
		for (int i = 0; i < count; i++) {
			seen = seen || bumped[i] == block;
		}
		if (!seen) {
			bumped[count++] = block;
			for (int speed = 0; speed < SPEED_COUNT; speed++) {
				if (speeds & (1u << speed)) {
					TerrainEpochs[speed * TERRAIN_BLOCK_COUNT + block]++;
				}
			}
		}
	}
}


bool AStarClass::Is_Fail_Closure_Valid(PathFailEntry const & entry, FootClass * foot)
{
	int why = 0;
	Refresh_Cell_Occupancy();
	// The blocks lie in the entry's array, so the cells of a later block can be fetched while this one is asked.
	PathFailBlock const * const end = entry.Blocks.data() + entry.Blocks.size();
	bool const valid = PathFailCache::Is_Closure_Valid(entry,
		[this](int block) { return(TerrainEpochs[block]); },
		[this, foot, end](PathFailBlock const & block) {
			enum { AHEAD = 12 };
			if (&block + AHEAD < end && (&block)[AHEAD].Dynamic) {
				char const * const neighbor = (char const *)Map.Array[(&block)[AHEAD].Neighbor];
				_mm_prefetch(neighbor, _MM_HINT_T0);
				_mm_prefetch(neighbor + 64, _MM_HINT_T0);
				_mm_prefetch((char const *)Map.Array[(&block)[AHEAD].From], _MM_HINT_T0);
			}
			return(Replay_Fail_Block(block, foot));
		}, &why);
	if (!valid && entry.HasClosure && IsFailCacheChecked) {
		DebugString("PATHFAIL closure dropped for %s (%d,%d): reason %d, %d blocks\n", foot->TClass->Name(), entry.Key.FromX, entry.Key.FromY, why, (int)entry.Blocks.size());
	}
	return(valid);
}


// Is the step still blocked? A step into a cell that was empty and unreserved when the certificate was made is
// blocked by the ground, which the terrain epoch holds. Only an occupier that lets the mover in can open it.
// Call Refresh_Cell_Occupancy before the first of a run of calls.
bool AStarClass::Replay_Fail_Block(PathFailBlock const & block, FootClass * foot)
{
	if (!block.Dynamic && !Cell_Slot_May_Be_Occupied(block.Neighbor)) {
		return(true);
	}
	CellClass * neighbor = Map.Array[block.Neighbor];
	CellClass * from = Map.Array[block.From];
	if (neighbor == NULL || from == NULL) {
		return(false);
	}
	if (!block.Dynamic && neighbor->Cell_Occupier(false) == NULL && neighbor->Cell_Occupier(true) == NULL) {
		return(true);
	}
	return(foot->Can_Enter_Cell(neighbor, (FacingType)block.Face, block.Height, from, UseLocomotorEnterCheck) >= MOVE_NO);
}


// Floods every cell the cell search could ever reach from the start, treating every step the mover may
// take as taken and ignoring the zone corridor, costs and limits. If the goal is out of that reach, no
// search of this request can find a path; `blocks` then holds each step the flood was refused. Returns
// false when the goal is reachable, which includes the search ending beside a blocked goal, or when the
// flood is too large to keep.
bool AStarClass::Compute_Fail_Closure(Cell const & from, Cell const & to, FootClass * foot, std::vector<PathFailBlock> & blocks, std::vector<std::pair<int, unsigned>> & terrain, bool & through_occupied)
{
	int const goal_slot = MAP_CELL_W * to.Y + to.X;
	int const start_slot = MAP_CELL_W * from.Y + from.X;
	if (goal_slot < 0 || goal_slot >= MAP_CELL_TOTAL || start_slot < 0 || start_slot >= MAP_CELL_TOTAL) {
		return(false);
	}
	CellClass * to_ptr = Map.Array[goal_slot];
	CellClass * from_ptr = Map.Array[start_slot];
	if (to_ptr == NULL || from_ptr == NULL) {
		return(false);
	}

	int const dest_height = Goal_Height(to_ptr);
	int const start_height = !foot->IsOnBridge ? from_ptr->Height : from_ptr->Height + BRIDGE_CELL_HEIGHT;
	if (start_slot == goal_slot && start_height == dest_height) {
		return(false);
	}

	// A closure that goes through what stands in the way depends on the terrain alone, so it is tried first.
	for (bool through : {true, false}) {
		Begin_Closure();
		blocks.clear();
		terrain.clear();
		std::vector<ClosureNode> open;
		open.push_back({start_slot, start_height});
		Reach_Closure_State(Fail_State(start_slot, from_ptr, start_height));
		if (Flood_Closure(open, to, foot, through, blocks, terrain)) {
			through_occupied = through;
			return(true);
		}
	}
	return(false);
}


void AStarClass::Begin_Closure(void)
{
	ClosureID++;
	if (ClosureID == 0) {
		std::fill(ClosureStamp.begin(), ClosureStamp.end(), 0u);
		ClosureID = 1;
	}
	ClosureStates.clear();
	std::fill(TerrainBlockStamp.begin(), TerrainBlockStamp.end(), 0u);
}


// Adds a state to the closure under way. Returns false when it was in it.
bool AStarClass::Reach_Closure_State(int state)
{
	if (ClosureStamp[state] == ClosureID) {
		return(false);
	}
	ClosureStamp[state] = ClosureID;
	ClosureStates.push_back(state);
	return(true);
}


// Follows every step the mover may take from the open nodes until the closure holds all it leads to, and adds
// the refused steps that something other than the terrain can open to `blocks`. A refused step into a state of
// the closure is left out, because nothing new is reached when it opens. `through_occupied` takes every
// occupied, reserved or walled cell as open. Returns as Compute_Fail_Closure does.
bool AStarClass::Flood_Closure(std::vector<ClosureNode> & open, Cell const & to, FootClass * foot, bool through_occupied, std::vector<PathFailBlock> & blocks, std::vector<std::pair<int, unsigned>> & terrain)
{
	enum {
		MAX_NODES = 150000,
		MAX_BLOCKS = 60000,
	};

	int const goal_slot = MAP_CELL_W * to.Y + to.X;
	CellClass const * to_ptr = Map.Array[goal_slot];
	int const dest_height = Goal_Height(to_ptr);
	bool const is_passive = foot->RTTI == RTTI_UNIT && ((UnitClass *)foot)->Class->IsPassive;
	int const speed = foot->TClass->Speed;
	auto touch = [&](int slot) {
		int const block = Terrain_Block(slot);
		if (TerrainBlockStamp[block] == 0) {
			TerrainBlockStamp[block] = 1;
			terrain.push_back({speed * TERRAIN_BLOCK_COUNT + block, TerrainEpochs[speed * TERRAIN_BLOCK_COUNT + block]});
		}
	};
	StepRules rules;
	Read_Step_Rules(foot, rules);

	while (!open.empty()) {
		ClosureNode const node = open.back();
		open.pop_back();
		CellClass * from_cell = Map.Array[node.Slot];
		CurrentCellHeight = node.Height;
		touch(node.Slot);

		for (int face = FACING_FIRST; face <= FACING_COUNT; face++) {
			int neighbor_slot;
			if (face == TUNNEL) {
				int const tube = from_cell->Tube;
				if (tube == -1) {
					continue;
				}
				Cell const exit_cell = Tubes[tube]->Exit;
				neighbor_slot = MAP_CELL_W * exit_cell.Y + exit_cell.X;
			} else {
				neighbor_slot = node.Slot + _offsets[face];
			}
			if (neighbor_slot < 0 || neighbor_slot >= MAP_CELL_TOTAL) {
				continue;
			}
			CellClass * neighbor = Map.Array[neighbor_slot];
			if (neighbor == NULL) {
				continue;
			}
			touch(neighbor_slot);

			// The search ends beside a goal that is blocked, and the goal may be blocked for the next mover.
			if (neighbor_slot == goal_slot && !is_passive && abs(node.Height - dest_height) <= 1) {
				return(false);
			}

			int const height = Step_Height(neighbor, from_cell, node.Height);
			int const state = Fail_State(neighbor_slot, neighbor, height);
			if (ClosureStamp[state] == ClosureID) {
				continue;
			}

			bool const is_tunnel_near = face == TUNNEL || neighbor->Tube != TUBE_NONE || from_cell->Tube != TUBE_NONE || node.Height == -1;
			bool const is_dynamic = is_tunnel_near || Path_Cell_Is_Dynamic(neighbor);
			bool is_open = Enter_Verdict(rules, foot, neighbor, (FacingType)face, from_cell) < MOVE_NO;
			if (!is_open && !is_tunnel_near) {
				bool bridge;
				if (!Is_Step_Open(rules, neighbor, from_cell, bridge)) {
					continue;
				}
				is_open = is_dynamic && through_occupied;
			}

			if (is_open) {
				if (neighbor_slot == goal_slot && height == dest_height) {
					return(false);
				}
				Reach_Closure_State(state);
				if ((int)ClosureStates.size() > MAX_NODES) {
					return(false);
				}
				open.push_back({neighbor_slot, height});
			} else {
				if ((int)blocks.size() >= MAX_BLOCKS) {
					return(false);
				}
				PathFailBlock block;
				block.Neighbor = neighbor_slot;
				block.From = node.Slot;
				block.Height = (short)node.Height;
				block.Face = (signed char)face;
				block.Dynamic = is_dynamic ? 1 : 0;
				blocks.push_back(block);
			}
		}
	}

	std::erase_if(blocks, [this](PathFailBlock const & block) {
		CellClass const * neighbor = Map.Array[block.Neighbor];
		return(ClosureStamp[Fail_State(block.Neighbor, neighbor, Step_Height(neighbor, Map.Array[block.From], block.Height))] == ClosureID);
	});
	// Every block is asked again at each repeat; in cell order the steps into one cell follow each other.
	std::stable_sort(blocks.begin(), blocks.end(), [](PathFailBlock const & a, PathFailBlock const & b) { return(a.Neighbor < b.Neighbor); });
	return(true);
}


/// <summary>
/// Runs the cell search with no corridor, or gives its failure without a search when a proof shows that the
/// goal is out of reach. The result is that of the search either way.
/// </summary>
PathStruct * AStarClass::Find_Path_Unconfined(Cell const & from, Cell const & to, FootClass * foot, FacingType * moves, int max_loops)
{
	int const start_slot = MAP_CELL_W * from.Y + from.X;
	bool const is_proof_kept = IsFailCacheEnabled && this == &Search && Recorder == NULL && Is_Terrain_Mover(foot)
		&& start_slot >= 0 && start_slot < MAP_CELL_TOTAL && Map.Array[start_slot] != NULL;
	if (!is_proof_kept) {
		return(Find_Path_Regular(from, to, foot, moves, max_loops, false));
	}

	PathFailKey key;
	key.ToX = to.X;
	key.ToY = to.Y;
	key.Type = (uintptr_t)foot->TClass;
	key.Rtti = foot->RTTI;
	key.Flags = Fail_Mover_Flags(foot);
	ClosureNode const start = {start_slot, Map.Array[start_slot]->Height + (foot->IsOnBridge ? BRIDGE_CELL_HEIGHT : 0)};
	bool const is_shut_off = Is_Goal_Shut_Off(key, start, foot);
	if (is_shut_off) {
		FailSharedHits++;
		if (!IsFailCacheChecked) {
			return(NULL);
		}
	}

	PathStruct * const path = Find_Path_Regular(from, to, foot, moves, max_loops, false);
	if (is_shut_off) {
		if (path != NULL) {
			FailDifferences++;
			DebugString("PATHFAIL CHECK DIFFERENCE for %s (%d,%d) to (%d,%d): a goal proven out of reach was reached\n", foot->TClass->Name(), from.X, from.Y, to.X, to.Y);
		}
		Count_Fail_Compared();
	} else if (path == NULL) {
		Note_Unreached_Goal(key, from, to, foot);
	}
	return(path);
}


// Does a proof show that the mover cannot reach the goal of the key from its start?
bool AStarClass::Is_Goal_Shut_Off(PathFailKey const & key, ClosureNode const & start, FootClass * foot)
{
	for (UnreachedGoal & goal : UnreachedGoals) {
		if (goal.Proof.Key == key && goal.Proof.HasClosure) {
			goal.Proof.HasClosure = goal.Proof.Generation == HierCacheGeneration && Does_Unreached_Goal_Hold(goal, start, foot);
			goal.WasUsed = goal.WasUsed || goal.Proof.HasClosure;
			return(goal.Proof.HasClosure);
		}
	}
	return(false);
}


// Does the proof hold for this mover and start? A start outside the closure, or a refused step that is open to
// the mover, only adds the states it leads to, so the closure grows by them and the proof stands unless they
// reach the goal.
bool AStarClass::Does_Unreached_Goal_Hold(UnreachedGoal & goal, ClosureNode const & start, FootClass * foot)
{
	PathFailEntry & proof = goal.Proof;
	for (std::pair<int, unsigned> const & block : proof.Terrain) {
		if (TerrainEpochs[block.first] != block.second) {
			return(false);
		}
	}

	Cell const to(proof.Key.ToX, proof.Key.ToY);
	std::vector<ClosureNode> open;
	auto add = [&](int slot, int height) {
		if (open.empty()) {
			Begin_Closure();
			for (int state : goal.States) {
				Reach_Closure_State(state);
			}
			for (std::pair<int, unsigned> const & seen : proof.Terrain) {
				TerrainBlockStamp[seen.first % TERRAIN_BLOCK_COUNT] = 1;
			}
		}
		if (Reach_Closure_State(Fail_State(slot, Map.Array[slot], height))) {
			open.push_back({slot, height});
		}
	};

	if (!goal.IsReached[Fail_State(start.Slot, Map.Array[start.Slot], start.Height)]) {
		add(start.Slot, start.Height);
	}
	Refresh_Cell_Occupancy();
	std::size_t kept = 0;
	std::vector<PathFailBlock> & blocks = proof.Blocks;
	for (std::size_t i = 0; i < blocks.size(); i++) {
		PathFailBlock const block = blocks[i];
		if (Replay_Fail_Block(block, foot)) {
			blocks[kept++] = block;
			continue;
		}
		CellClass const * neighbor = Map.Array[block.Neighbor];
		CellClass const * from = Map.Array[block.From];
		if (neighbor == NULL || from == NULL) {
			return(false);
		}
		int const height = Step_Height(neighbor, from, block.Height);
		if (neighbor->CellID == to && height == Goal_Height(neighbor)) {
			return(false);
		}
		add(block.Neighbor, height);
	}
	blocks.resize(kept);
	if (open.empty()) {
		return(true);
	}

	std::size_t const known = goal.States.size();
	if (!Flood_Closure(open, to, foot, goal.IsThroughOccupied, blocks, proof.Terrain)) {
		return(false);
	}
	goal.States = ClosureStates;
	for (std::size_t i = known; i < goal.States.size(); i++) {
		goal.IsReached[goal.States[i]] = true;
	}
	return(true);
}


// Counts a failed search for a goal, and works out a proof for the searches that follow once there were
// enough of them to pay for it.
void AStarClass::Note_Unreached_Goal(PathFailKey const & key, Cell const & from, Cell const & to, FootClass * foot)
{
	enum { MIN_TRIES = 200 };	// a shorter search costs less than a proof
	if (RegularTries < MIN_TRIES) {
		return;
	}

	auto known = std::find_if(UnreachedGoals.begin(), UnreachedGoals.end(), [&key](UnreachedGoal const & goal) { return(goal.Proof.Key == key); });
	if (known == UnreachedGoals.end()) {
		if (UnreachedGoals.size() < UNREACHED_GOALS) {
			known = UnreachedGoals.emplace(UnreachedGoals.end());
		} else {
			known = UnreachedGoals.begin() + NextUnreachedGoal;
			NextUnreachedGoal = (NextUnreachedGoal + 1) % UNREACHED_GOALS;
			*known = UnreachedGoal();
		}
		known->Proof.Key = key;
	}

	if (++known->Failures < known->Wait) {
		return;
	}
	enum { MAX_WAIT = 256 };
	known->Wait = known->WasUsed ? 2 : std::min(known->Wait * 2, (int)MAX_WAIT);
	known->Failures = 0;
	known->WasUsed = false;
	known->Proof.HasClosure = Compute_Fail_Closure(from, to, foot, known->Proof.Blocks, known->Proof.Terrain, known->IsThroughOccupied);
	known->Proof.Generation = HierCacheGeneration;
	if (known->Proof.HasClosure) {
		known->States = ClosureStates;
		known->IsReached.assign(2 * MAP_CELL_TOTAL, false);
		for (int state : known->States) {
			known->IsReached[state] = true;
		}
	}
}
