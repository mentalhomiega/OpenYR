/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 ******************************************************************************/

#pragma once

#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

// Failed path searches, remembered. A unit that cannot reach its goal asks again every guard
// cycle and gets the same answer after the same long search. A search that failed twice is run a
// third time with a recorder beside it, which notes every cell the search read, as far as the
// verdict of the cell depends on it, and every verdict that depends on what stands in the cell.
// The next identical request replays the record: if every cell still reads the same and every
// verdict still comes out the same, the search is certain to fail again and is skipped.
//
// The search is a function of its request, of the map cells it reads and of the zone graph.
// A cell's reading is split in two. Its signature holds what the search reads of the terrain:
// heights, ramps, bridge flags, tunnel, passability, whether the ground is closed to the mover,
// and a wall or crate overlay. Its dirty flag says that something stands in it or has reserved
// it, or a wall or crate lies on it, so the verdict reads the objects as well; the verdicts of
// such cells are asked again at replay. The zone graph is held by a generation number.

// What a search reads of one cell, apart from the objects in it.
struct PathCellState {
	uint64_t Sig = 0;
	bool Dirty = false;			// the verdict of the cell reads objects, not terrain alone
	bool Adjacent = false;		// objects stand in the cells around it
};

// A PathFailKey flag: the mover avoids threats, so its record holds the closure proof only.
inline constexpr int PATHFAIL_KEY_AVOIDS_THREATS = 64;

// Everything of the request and of the mover that the search reads outside the map.
struct PathFailKey {
	int FromX = 0;
	int FromY = 0;
	int ToX = 0;
	int ToY = 0;
	uintptr_t Type = 0;
	int Rtti = 0;
	int Flags = 0;

	bool operator==(PathFailKey const & other) const;
};

// One cell the search read.
struct PathFailCell {
	int Slot = 0;
	uint64_t Sig = 0;
	bool Dirty = false;
	bool AdjacentSeen = false;		// the search asked whether objects stand around it
	bool AdjacentValue = false;
};

// One verdict of a dirty cell: the answer of the mover's cell entry test, and the step cost
// the search priced it at. Cost is NaN where the search did not price the step.
struct PathFailProbe {
	int Neighbor = 0;
	int From = -1;				// slot of the cell the step starts in, or -1 for none
	int Height = 0;
	float Cost = 0;
	signed char Face = 0;
	signed char Move = 0;
	unsigned char Kind = 0;		// PATHFAIL_PROBE_*
};

enum {
	PATHFAIL_PROBE_SEARCH = 0,		// a step of the cell search
	PATHFAIL_PROBE_REACHABLE = 1,	// a test of the subzone flood after a failure
};

// One step the search cannot take. A closure certificate holds every blocked step out of the cells a
// search could reach; while all of them stay blocked, the goal stays out of reach.
struct PathFailBlock {
	int Neighbor = 0;
	int From = 0;
	short Height = 0;
	signed char Face = 0;
	unsigned char Dynamic = 0;	// the cell was occupied, reserved or walled, so the step is tested again each time
};

// The lines the search writes to the log, in order, so that a skipped search writes them too.
enum {
	PATHFAIL_LOG_NO_HS = 1,
	PATHFAIL_LOG_REGULAR = 2,
};

struct PathFailEntry {
	PathFailKey Key;
	unsigned Generation = 0;
	bool HasExact = false;				// Cells and Probes record the whole search
	bool HasClosure = false;			// Blocks shut the goal off from every cell the search could reach
	std::vector<std::pair<int, unsigned>> Terrain;	// the terrain blocks the closure touches and their epochs
	std::vector<PathFailCell> Cells;
	std::vector<PathFailProbe> Probes;
	std::vector<PathFailBlock> Blocks;
	std::vector<unsigned char> Logs;
	int Context[6] = {0, 0, 0, 0, 0, 0};	// the values the log lines print
};

class PathFailCache
{
	public:
		enum {
			SLOTS = 256,
			PENDING_SLOTS = 256,
			MAX_CELLS = 20000,			// the most cells one entry may hold
			CELL_BUDGET = 400000,		// the most cells all entries may hold
		};

		explicit PathFailCache(int map_cells);

		// The entry for a request, or NULL when none was recorded under this generation.
		PathFailEntry const * Find(PathFailKey const & key, unsigned generation) const;

		// Has a search of this request failed, without a record being taken?
		bool Seen_Failure(PathFailKey const & key, unsigned generation) const;
		void Note_Failure(PathFailKey const & key, unsigned generation);
		void Forget_Failure(PathFailKey const & key);

		void Erase(PathFailKey const & key);
		void Clear(void);

		// Is every cell as it was and every verdict the same? `state` takes a cell slot and gives its
		// PathCellState; `replay` takes a PathFailProbe and says whether it still gives the same answer.
		// When not, `why` (if given) is set to the first difference: 1 terrain signature, 2 dirty flag,
		// 3 adjacency answer, 4 verdict.
		template<class StateFn, class ReplayFn>
		static bool Is_Valid(PathFailEntry const & entry, StateFn && state, ReplayFn && replay, int * why = NULL)
		{
			int dummy = 0;
			int & reason = why != NULL ? *why : dummy;
			for (PathFailCell const & cell : entry.Cells) {
				PathCellState const now = state(cell.Slot);
				if (now.Sig != cell.Sig) {
					reason = 1;
					return(false);
				}
				if (now.Dirty != cell.Dirty) {
					reason = 2;
					return(false);
				}
				if (cell.AdjacentSeen && now.Adjacent != cell.AdjacentValue) {
					reason = 3;
					return(false);
				}
			}
			for (PathFailProbe const & probe : entry.Probes) {
				if (!replay(probe)) {
					reason = 4;
					return(false);
				}
			}
			return(true);
		}

		// Does the closure certificate still hold? `epoch` takes a terrain block and gives its current
		// epoch, and `replay` takes a PathFailBlock and says whether the step is still blocked.
		template<class EpochFn, class ReplayFn>
		static bool Is_Closure_Valid(PathFailEntry const & entry, EpochFn && epoch, ReplayFn && replay, int * why = NULL)
		{
			int dummy = 0;
			int & reason = why != NULL ? *why : dummy;
			if (!entry.HasClosure) {
				reason = 0;
				return(false);
			}
			for (std::pair<int, unsigned> const & block : entry.Terrain) {
				if (epoch(block.first) != block.second) {
					reason = 1;
					return(false);
				}
			}
			for (PathFailBlock const & block : entry.Blocks) {
				if (!replay(block)) {
					reason = block.Dynamic ? 3 : 2;
					return(false);
				}
			}
			return(true);
		}

		// Recording. Begin starts a record of a search, the Note calls add to it, and Finish stores it
		// as the entry for the request when the search failed, or drops it.
		void Begin_Record(PathFailKey const & key, unsigned generation);
		bool Is_Recording(void) const { return(Recording); }

		// Leaves the cells and verdicts out of the record under way, so only a closure proof can store it.
		void Drop_Exact(void) { Overflowed = true; }

		// Notes a cell the search read and returns what the record holds of it. `read` gives the cell's
		// PathCellState; it is called for the first note of each cell only.
		template<class ReadFn>
		PathFailCell const & Note_Cell(int slot, ReadFn && read)
		{
			if (Overflowed) {
				return(Overrun);
			}
			if (Stamp[slot] == RecordID) {
				return(Pending.Cells[Where[slot]]);
			}
			if (Pending.Cells.size() >= MAX_CELLS) {
				Overflowed = true;
				return(Overrun);
			}
			PathCellState const state = read();
			Stamp[slot] = RecordID;
			Where[slot] = (int)Pending.Cells.size();
			PathFailCell cell;
			cell.Slot = slot;
			cell.Sig = state.Sig;
			cell.Dirty = state.Dirty;
			Pending.Cells.push_back(cell);
			return(Pending.Cells.back());
		}

		void Note_Adjacent(int slot, bool adjacent);
		void Note_Probe(PathFailProbe const & probe)
		{
			if (!Overflowed) {
				Pending.Probes.push_back(probe);
			}
		}
		void Note_Log(unsigned char line) { Pending.Logs.push_back(line); }
		void Set_Context(int const (& context)[6]);

		// Adds the closure certificate to the record.
		void Set_Closure(std::vector<std::pair<int, unsigned>> && terrain, std::vector<PathFailBlock> && blocks);

		// Stores the record when `failed`; returns whether it was stored. A record whose cells overran
		// MAX_CELLS is stored by its certificate alone, and dropped when it has none.
		bool Finish_Record(bool failed);
		void Abort_Record(void);

		int Entry_Count(void) const;
		int Total_Cells(void) const { return(TotalCells); }

	private:
		static unsigned Hash(PathFailKey const & key);
		static int Weight(PathFailEntry const & entry);

		std::vector<std::unique_ptr<PathFailEntry>> Entries;
		struct PendingFailure {
			PathFailKey Key;
			unsigned Generation = 0;
			bool Used = false;
		};
		std::vector<PendingFailure> Failures;
		int TotalCells = 0;

		bool Recording = false;
		bool Overflowed = false;
		PathFailEntry Pending;
		PathFailCell Overrun;		// stands in for a cell once the record has overflowed
		std::vector<unsigned> Stamp;
		std::vector<int> Where;
		unsigned RecordID = 0;
};
