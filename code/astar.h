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

#pragma once

#include "_astar.h"
#include "coord.h"
#include "nodes.h"
#include "pathfail.h"
#include "priority.h"
#include "vector.h"

#include <optional>
#include <cstring>
#include <set>
#include <utility>
#include <vector>

#include "facing.hh"
#include "land.hh"
#include "move.hh"
#include "mzone.hh"
#include "zone.hh"

class CellClass;
class FootClass;
class TechnoClass;
template<class T> class DynamicVectorClass;
template<class T> class TRect;
typedef TRect<int> Rect;

class AStarClass
{
	public:
		enum ObstacleAvoidanceType {
			AVOIDANCE_NONE, /// Moving obstacles are ignored
			AVOIDANCE_SOFT, /// Moving obstacles are preferred to be routed around
			AVOIDANCE_HARD, /// Moving obstacles have to be routed around
		};

		/*-----------------------------------------------------------------------------------
		**	Constructor & destructors.
		*/
		AStarClass(void);
		~AStarClass(void);

		/* -----------------------------------------------------------------------------------
		 * Main path finding routine
		 */
		PathStruct * Find_Path(Cell const & from, Cell const & to, FootClass * foot, FacingType * moves, int max_loops, MZoneType mzone, ObstacleAvoidanceType avoidance);

		/* -----------------------------------------------------------------------------------
		 * Shared / infrastructure
		 */
		void Clear(void);
		void Reset(void);
		void Update_Map_Dimensions(Rect const & dimensions);

		// Call after any change to the subzone graph; remembered corridors are then discarded.
		void Invalidate_Hierarchical_Cache(void) { HierCacheGeneration++; }

		// Brings this pathfinder's tables in line with every map change `main` has been told of, so that
		// its next search gives the result `main` would. Call it on the main thread before each use.
		void Follow(AStarClass const & main);

		// A quiet pathfinder writes no log lines from a search.
		void Set_Quiet(bool quiet) { IsQuiet = quiet; }

		// A worker pathfinder serves requests in an order that depends on thread timing, so its
		// regular search must not read corridor entries left by an earlier search.
		void Set_Worker(bool worker) { IsWorker = worker; }

		// True while a failed search is being recorded for the failure cache. MapClass::Build_Reachable_Subzones
		// tells the record of the cells it tests and the verdicts it gets.
		bool Is_Recording(void) const { return(Recorder != NULL); }
		// The terrain a failed search was certified on changed: a cell's height, ramp, bridge flags,
		// tunnel or the land type's closure to some mover. CellClass tells it, and the search counts it
		// against the blocks of 8 by 8 cells around the cell. `speeds` holds a bit for each speed type the
		// change matters to.
		void Note_Terrain_Change(Cell const & cell, unsigned speeds);
		void Note_Reachable_Start(FootClass const * foot, CellClass const * cell);
		void Note_Reachable_Probe(FootClass const * foot, CellClass const * cell, FacingType facing, int height, MoveType move);

		/* -----------------------------------------------------------------------------------
		 * Query / estimation (non-path-building)
		 */
		int Test_Cell_Walk(Cell const & from, Cell const & to, FootClass const * foot, bool from_bridge, bool to_bridge, MZoneType mzone);

	private:
		struct RegularNode {
			CellClass ** CellSlot; /// Slot in Map.Array holding this node's cell

			/*
			 * This is the elevation this node stands at -- the cell's own height, plus the
			 * bridge deck offset when the node is on the bridge rather than under it.
			 */
			int CellHeight;

			/*
			 * Pointer to the node this one was reached from, or NULL for the starting cell.
			 * The finished route is recovered by walking the chain back from the destination.
			 */
			RegularNode * Parent;

			/*
			 * This is the total cost of the steps taken to reach this node from the cell the
			 * search started at.
			 */
			float MovementCost;

			/*
			 * This is the number of cells on the route to this node, the starting cell
			 * included. It becomes the length of the finished path.
			 */
			int PathLength;
		};

		// An entry of either search's open set. It holds no more than the sort needs, because the queue copies entries often.
		struct OpenNode {
			int NodeIndex = 0;		// the node's place in the pool

			/*
			 * This is the value the open set orders its entries by. In the regular search it is the node's
			 * MovementCost plus a straight line estimate of the distance left to run. In the hierarchical
			 * search it is the accumulated cost of reaching the subzone -- its passability, the threat the
			 * house sees along the way, and a small penalty for crossing a block boundary.
			 */
			float Score = 0;

			bool operator==(const OpenNode & other) const { return((double)Score == (double)other.Score); }
			bool operator!=(const OpenNode & other) const { return((double)Score != (double)other.Score); }
			bool operator<(const OpenNode & other) const { return((double)Score < (double)other.Score); }
			bool operator>(const OpenNode & other) const { return((double)Score > (double)other.Score); }
			bool operator<=(const OpenNode & other) const { return((double)Score <= (double)other.Score); }
			bool operator>=(const OpenNode & other) const { return((double)Score >= (double)other.Score); }
		};

		struct RegularNodePool {
			/*
			 * These are all the search nodes one path attempt may use. They are handed out
			 * in order and never individually released.
			 */
			RegularNode Nodes[131072];

			/*
			 * This is the number of nodes handed out so far, and so the index the next one
			 * comes from. Emptying the pool is a matter of zeroing it.
			 */
			int ActiveCount;
			RegularNodePool(void) : ActiveCount(0) {}
		};

	private:
		/* ----------------------------------------------------------------------------------
		 * Regular pathfinder (cell-level A*)
		 */
		PathStruct * Find_Path_Regular(Cell const & from, Cell const & to, FootClass * foot, FacingType * moves, int max_loops, bool with_hs);
		OpenNode Create_Node(RegularNode * parent, CellClass ** cell, Cell const & to, float movement_cost);

		// A cell and the height a mover stands at in it.
		struct ClosureNode {
			int Slot;
			int Height;
		};

		// What the entry test asks of the mover before it looks at what stands in the cell, read once for a whole search.
		struct StepRules {
			bool IsUsable;					// false when the mover's own test has to be asked everywhere
			bool IsInfantry;
			bool IsHeldOnMap;
			bool IsClosed[LAND_COUNT];		// the lands the mover cannot cross
			float StepCost[FACING_COUNT];	// the price of a step with the verdict MOVE_OK
		};
		void Read_Step_Rules(FootClass * foot, StepRules & rules);
		bool Is_Step_Open(StepRules const & rules, CellClass const * cell, CellClass const * from, bool & bridge) const;
		MoveType Enter_Verdict(StepRules const & rules, FootClass * foot, CellClass const * cell, FacingType face, CellClass const * from);
		double Get_Movement_Cost(CellClass ** from, CellClass ** to, bool bridge, MoveType move, FootClass * foot);
		void Apply_Path_Collision_Avoidance(FootClass * foot);
		FootClass * Find_Moving_Blocker(Cell const & cell, int cell_height);
		PathStruct * Build_Final_Path(OpenNode const & final_node, FacingType * moves);
		void Cut_Corners(PathStruct * path, FootClass * foot);
		int Try_Diagonal_Shortcut(FootClass * foot, FacingType * moves, unsigned int * heights, int initial_first_leg_length, int initial_second_leg_length, Cell & cell);
		void Optimize_Moves(PathStruct * path, FootClass * foot);
		void Splice_Path(FacingType * moves, int start_index, int end_index, int & splice_index, Cell & cell);
		bool Plot_Straight_Line(FacingType * moves, int move_count, Cell const & from, Cell const & to, FootClass * foot, int cell_height, bool fearless);

		/* ----------------------------------------------------------------------------------
		 * Hierarchical pathfinder (subzone-level A*)
		 */
		PathStruct * Search_Path(Cell const & from, Cell const & to, FootClass * foot, FacingType * moves, int max_loops, MZoneType mzone, ObstacleAvoidanceType avoidance);
		bool Make_Fail_Key(Cell const & from, Cell const & to, FootClass const * foot, int max_loops, MZoneType mzone, ObstacleAvoidanceType avoidance, PathFailKey & key) const;
		bool Is_Fail_Entry_Valid(PathFailEntry const & entry, FootClass * foot);
		bool Replay_Fail_Probe(PathFailProbe const & probe, FootClass * foot);
		void Replay_Fail_Logs(PathFailEntry const & entry, FootClass const * foot) const;
		PathStruct * Check_Fail_Hit(PathFailEntry const & entry, bool closure, Cell const & from, Cell const & to, FootClass * foot, FacingType * moves, int max_loops, MZoneType mzone, ObstacleAvoidanceType avoidance);
		void Count_Fail_Compared(void);
		void Abort_Fail_Record(void);
		bool Note_Search_Cell(int slot, CellClass const * cell);
		static int Terrain_Block(int slot);
		bool Compute_Fail_Closure(Cell const & from, Cell const & to, FootClass * foot, std::vector<PathFailBlock> & blocks, std::vector<std::pair<int, unsigned>> & terrain, bool & through_occupied);
		void Begin_Closure(void);
		bool Reach_Closure_State(int state);
		bool Flood_Closure(std::vector<ClosureNode> & open, Cell const & to, FootClass * foot, bool through_occupied, std::vector<PathFailBlock> & blocks, std::vector<std::pair<int, unsigned>> & terrain);
		bool Is_Fail_Closure_Valid(PathFailEntry const & entry, FootClass * foot);
		static bool Is_Terrain_Mover(FootClass const * foot);
		static int Fail_Mover_Flags(FootClass const * foot);
		static int Fail_State(int slot, CellClass const * cell, int height);
		// A goal that searches with no corridor failed to reach. The proof holds for every mover of the key's
		// type that starts from one of the states, so the units of one order share it.
		struct UnreachedGoal {
			PathFailEntry Proof;				// Key without the start cell, and the closure once HasClosure
			std::vector<int> States;			// the states the failed search could reach, by Fail_State
			std::vector<bool> IsReached;		// whether each state is one of them
			bool IsThroughOccupied = false;		// the closure takes occupied cells as open
			int Failures = 0;					// failed searches since the last attempt at a proof
			int Wait = 2;						// how many it takes to try again; doubles when a proof went unused
			bool WasUsed = false;
		};
		PathStruct * Find_Path_Unconfined(Cell const & from, Cell const & to, FootClass * foot, FacingType * moves, int max_loops);
		bool Is_Goal_Shut_Off(PathFailKey const & key, ClosureNode const & start, FootClass * foot);
		bool Does_Unreached_Goal_Hold(UnreachedGoal & goal, ClosureNode const & start, FootClass * foot);
		void Note_Unreached_Goal(PathFailKey const & key, Cell const & from, Cell const & to, FootClass * foot);
		bool Replay_Fail_Block(PathFailBlock const & block, FootClass * foot);
		float Price_Step(double cost, FacingType face) const;
		float Step_Cost(CellClass ** from, CellClass ** to, bool bridge, MoveType move, FootClass * foot, FacingType face);
		void Log_No_Hierarchy(Cell const & hs_from, Cell const & hs_to);
		void Log_Regular_Failure(Cell const & hs_from, Cell const & hs_to, FootClass const * foot, int from_zone, int to_zone);
		bool Find_Path_Hierarchical(Cell const & from, Cell const & to, MZoneType mzone, FootClass const * foot);
		bool Search_Hierarchical(Cell const & from, Cell const & to, MZoneType mzone, FootClass const * foot);
		void Ban_Blocked_Subzone_Edges(FootClass const * foot);
		bool Subzone_Edge_Banned(int subzone1, int subzone2, int subzone_level);
		void Ban_Subzone_Edge(int subzone1, int subzone2, int subzone_level);
		void Ban_Neighborhood_Subzone_Edges(int subzone, int subzone_level);

	private:
		/* -----------------------------------------------------------------------------------
		 * Regular pathfinding state.
		 */

		/// Unused
		bool field_0;

		/*
		 * If bridges are to be shunned, then this flag will be true. A step onto one costs
		 * several times the usual amount, so a longer route along the ground wins out.
		 */
		bool IsAvoidBridges;

		/// Unused
		bool field_2;

		/*
		 * If paths are to be kept from crossing one another, then this flag will be true. The
		 * cells that slower objects in the way are about to walk through are priced up, so a
		 * faster object routes around them instead of queueing behind.
		 */
		bool IsAvoidPathCollision;

		/*
		 * This scales the cost of every step the search prices, before the small per facing
		 * tie-breaker is added on. Raising it makes terrain weigh heavier than distance.
		 */
		float MovementCostMultiplier;

		/*
		 * If the object's locomotor is to have a say in whether a cell may be entered, then
		 * this flag will be true. With it false only the terrain is consulted, so a route may
		 * be plotted through cells the object could not actually travel into.
		 */
		bool UseLocomotorEnterCheck;

		/*
		 * This is the pool of cell and parent records the finished route is recovered from.
		 * The open set entries handed to the RegularQueue name these rather than holding a
		 * cell of their own.
		 */
		RegularNodePool * RegularNodes;

		/*
		 * This is the open set for the cell level search, ordered by score so that the most
		 * promising cell reached so far is always the next one expanded.
		 */
		PriorityQueueClass<OpenNode> * RegularQueue;

		// A cell or subzone was visited by the search whose UniqueID its Stamp holds, at the cost beside it.
		struct VisitMark {
			int Stamp;
			float Cost;
		};

		// One mark for each cell at ground level, and one for each cell up on a bridge deck.
		std::vector<VisitMark> RegularVisits;
		std::vector<VisitMark> RegularBridgeVisits;

		/*
		 * This is the stamp written into the visit and cost tables by the current search.
		 * Bumping it invalidates every table at a stroke, so they only have to be cleared
		 * for real on the rare occasion that it wraps around.
		 */
		int UniqueID;

		/*
		 * This records the speed of the object the current path is being built for, taken
		 * from its type as the search starts.
		 */
		int ObjectSpeed;

		/*
		 * This is the elevation the node being expanded stands at. It decides whether a
		 * neighboring cell is entered at ground level or up on its bridge deck.
		 */
		int CurrentCellHeight;

		/*
		 * This is the elevation the destination must be reached at -- the deck height when the
		 * cell is spanned by a bridge. Arriving at any other elevation is not arriving.
		 */
		int DestCellHeight;

		/*
		 * If the regular search is to be confined to the hierarchical corridor, then this flag
		 * will be true. It is cleared when the corridor proves unwalkable and no alternative
		 * route is left, which lets the retry search the map unrestricted.
		 */
		bool IsHSEnabled;

		/*
		 * This specifies how hard the current request should try to route around objects that
		 * are themselves on the move. A blocking object costs four times the normal amount
		 * under AVOIDANCE_SOFT and a thousand times that under AVOIDANCE_HARD.
		 */
		ObstacleAvoidanceType Avoidance;

		/* -----------------------------------------------------------------------------------
		 * Hierarchical pathfinding state.
		 */

		/*
		 * These are the stamps marking the subzones that make up the finished corridor at
		 * each level. The next finer level and the regular search may expand only within it.
		 */
		int * HierOnPath[SUBZONE_COUNT];

		/*
		 * These mark which subzones the current search has reached and the cheapest score each
		 * was reached at, one table per level of coarseness. A subzone is reopened when it is
		 * reached below this cost.
		 */
		std::vector<VisitMark> HierVisits[SUBZONE_COUNT];

		/*
		 * The nodes one level of the hierarchical search reaches, in the order it reached
		 * them. A node names its parent by its position here, so this outlives the queue
		 * entries taken from it and is emptied for every level.
		 */
		std::vector<AStarHierarchicalNode> HierNodePool;

		/*
		 * This is the open set for the hierarchical search, ordered by score so that the
		 * cheapest subzone reached so far is always the next one expanded.
		 */
		PriorityQueueClass<OpenNode> * HierQueue;

		/*
		 * This is how far the regular search has progressed along the fine subzone corridor,
		 * expressed as an index into HierSubzonePath. It advances a step each time the search
		 * enters the next subzone the corridor calls for.
		 */
		int HierNodeIndex;

		/*
		 * This is the cell where the regular search last advanced into the next subzone of
		 * the fine corridor. A failed search is presumed to have choked here, so this is
		 * where the retry logic looks for subzone links to ban.
		 */
		Cell HierLastNodeCell;

		/*
		 * Subzone graph edges found to be blocked during the current path attempt,
		 * per hierarchy level; the hierarchical search refuses to expand across
		 * these when it retries after a regular pathfinding failure
		 */
		std::set<std::pair<int, int>> HierBannedEdges[SUBZONE_COUNT];

		/*
		 * Ordered list of subzone IDs forming the hierarchical path per level
		 */
		int HierSubzonePath[SUBZONE_COUNT][500];

		/*
		 * Number of valid entries in each hierarchical subzone path
		 */
		int HierSubzonePathCount[SUBZONE_COUNT];

		/* -----------------------------------------------------------------------------------
		 * Remembered corridors. A first-try hierarchical search for a unit that does not avoid
		 * threats depends only on the start and goal subzones, the movement zone and the
		 * subzone graph, so its result is kept until the graph changes.
		 */
		struct HierCacheKey {
			int Subzones[2][SUBZONE_COUNT];
			int MZone;
			unsigned int ThreatMap;		// HouseClass::ThreatMapID for a unit that avoids threats, or 0
			int Avoidance[2];			// the bits of its FootClass::Threat_Avoidance_Value, or 0
			bool operator==(HierCacheKey const & other) const { return(memcmp(this, &other, sizeof(HierCacheKey)) == 0); }
		};

		struct HierCacheEntry {
			unsigned int Generation = 0;
			HierCacheKey Key;
			bool Found = false;		// the search found a corridor, which Path holds
			std::vector<int> Path[SUBZONE_COUNT];
		};

		enum { HIER_CACHE_SLOTS = 1024 };

		bool Make_Hier_Cache_Key(Cell const & from, Cell const & to, MZoneType mzone, FootClass const * foot, HierCacheKey & key) const;
		void Store_Hier_Cache(HierCacheEntry & entry, HierCacheKey const & key, bool found) const;
		void Restore_Hier_Cache(HierCacheEntry const & entry);
		bool Check_Hier_Cache_Hit(Cell const & from, Cell const & to, MZoneType mzone, FootClass const * foot, HierCacheEntry const & entry);

		unsigned int HierCacheGeneration;
		HierCacheEntry * HierCache;
		bool IsHierCacheEnabled;
		bool IsHierCacheChecked;
		unsigned int HierCacheLookups;
		unsigned int HierCacheHits;
		unsigned int HierCacheCompared;
		unsigned int HierCacheDifferences;

		/* -----------------------------------------------------------------------------------
		 * State a search once kept on the map or in statics, held here so that two
		 * pathfinders can search at once.
		 */

		// The path control structure and cell heights Build_Final_Path hands out.
		PathStruct FinalPath;
		unsigned int FinalHeights[PATH_LENGTH_MAX + 1];

		// The cells an avoidance search prices up, one byte a map cell and one for the off-map cell.
		std::vector<unsigned char> PredictedPath;
		int PredictedPathCount;

		bool IsQuiet;
		bool IsWorker;

		/* -----------------------------------------------------------------------------------
		 * Remembered failures (pathfail.h). Only the main pathfinder keeps them.
		 */
		PathFailCache * FailCache;
		PathFailCache * Recorder;			// FailCache while a search is recorded, otherwise NULL
		bool IsFailCacheEnabled;
		bool IsFailCacheChecked;
		int RecordSpeed;
		std::vector<unsigned char> LogEvents;	// the log lines of the last search, as PATHFAIL_LOG_*
		int LogContext[6];						// what they print: the subzone cells and the zones
		unsigned FailHits;
		unsigned FailRecords;
		unsigned FailCompared;
		unsigned FailDifferences;
		unsigned FailClosureHits;
		unsigned FailLogDifferences;
		unsigned FailSharedHits;
		std::vector<unsigned> TerrainEpochs;
		std::vector<unsigned> TerrainBlockStamp;
		std::vector<unsigned> ClosureStamp;
		unsigned ClosureID;

		enum { UNREACHED_GOALS = 8 };
		std::vector<UnreachedGoal> UnreachedGoals;
		int NextUnreachedGoal;
		std::vector<int> ClosureStates;			// the states of the last closure
		int RegularTries;						// how many nodes the last cell search expanded

		// How many occupiers wait one behind the other from a cell on, for each cell and level. A length is
		// good for one search, whose number its Stamp holds.
		struct ChainMark {
			unsigned Stamp;
			int Length;
		};
		enum { CHAIN_LIMIT = 10 };
		std::vector<ChainMark> Chains;
		unsigned ChainID;
		int Moving_Chain_Length(CellClass const * cell, bool on_bridge);
		void Forget_Chains(void);

		// Counts of the map changes this pathfinder was told of, and of those it last followed.
		unsigned int DimensionSerial;
		unsigned int ResetSerial;
		unsigned int FollowedDimensionSerial;
		unsigned int FollowedResetSerial;
		unsigned int FollowedCacheGeneration;

		void Size_Search_Tables(void);

		bool Is_Predicted_Path(CellClass const * cell) const;
		void Toggle_Predicted_Path(CellClass const * cell);
};

/* -----------------------------------------------------------------------------------
 * File-scope helpers
 */
Cell Follow_Path(Cell const & cell, int count, FacingType const * path);

int Map_Cell_Index(Cell const & cell);
int Map_Cell_Count(void);

extern int AStarFacingToOffset[FACING_COUNT];
