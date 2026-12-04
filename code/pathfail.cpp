/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 ******************************************************************************/

#include "pathfail.h"

#include <algorithm>
#include <utility>


bool PathFailKey::operator==(PathFailKey const & other) const
{
	return(FromX == other.FromX && FromY == other.FromY && ToX == other.ToX && ToY == other.ToY
		&& Type == other.Type && Rtti == other.Rtti && Flags == other.Flags);
}


PathFailCache::PathFailCache(int map_cells) :
	Entries(SLOTS),
	Failures(PENDING_SLOTS),
	Stamp(map_cells > 0 ? map_cells : 1, 0),
	Where(map_cells > 0 ? map_cells : 1, 0)
{
}


int PathFailCache::Weight(PathFailEntry const & entry)
{
	return((int)entry.Cells.size() + (int)entry.Blocks.size() / 2);
}


unsigned PathFailCache::Hash(PathFailKey const & key)
{
	unsigned hash = 2166136261u;
	auto mix = [&hash](unsigned value) {
		hash = (hash ^ value) * 16777619u;
	};
	mix((unsigned)key.FromX);
	mix((unsigned)key.FromY);
	mix((unsigned)key.ToX);
	mix((unsigned)key.ToY);
	mix((unsigned)key.Type);
	mix((unsigned)key.Rtti);
	mix((unsigned)key.Flags);
	return(hash ^ (hash >> 15));
}


PathFailEntry const * PathFailCache::Find(PathFailKey const & key, unsigned generation) const
{
	std::unique_ptr<PathFailEntry> const & entry = Entries[Hash(key) % SLOTS];
	if (entry != nullptr && entry->Generation == generation && entry->Key == key) {
		return(entry.get());
	}
	return(NULL);
}


bool PathFailCache::Seen_Failure(PathFailKey const & key, unsigned generation) const
{
	PendingFailure const & failure = Failures[Hash(key) % PENDING_SLOTS];
	return(failure.Used && failure.Generation == generation && failure.Key == key);
}


void PathFailCache::Note_Failure(PathFailKey const & key, unsigned generation)
{
	PendingFailure & failure = Failures[Hash(key) % PENDING_SLOTS];
	failure.Used = true;
	failure.Generation = generation;
	failure.Key = key;
}


void PathFailCache::Forget_Failure(PathFailKey const & key)
{
	PendingFailure & failure = Failures[Hash(key) % PENDING_SLOTS];
	if (failure.Used && failure.Key == key) {
		failure.Used = false;
	}
}


void PathFailCache::Erase(PathFailKey const & key)
{
	std::unique_ptr<PathFailEntry> & entry = Entries[Hash(key) % SLOTS];
	if (entry != nullptr && entry->Key == key) {
		TotalCells -= Weight(*entry);
		entry.reset();
	}
}


void PathFailCache::Clear(void)
{
	for (std::unique_ptr<PathFailEntry> & entry : Entries) {
		entry.reset();
	}
	for (PendingFailure & failure : Failures) {
		failure.Used = false;
	}
	TotalCells = 0;
	Recording = false;
}


int PathFailCache::Entry_Count(void) const
{
	int count = 0;
	for (std::unique_ptr<PathFailEntry> const & entry : Entries) {
		if (entry != nullptr) {
			count++;
		}
	}
	return(count);
}


void PathFailCache::Begin_Record(PathFailKey const & key, unsigned generation)
{
	Pending = PathFailEntry();
	Pending.Key = key;
	Pending.Generation = generation;
	Overflowed = false;
	Recording = true;
	RecordID++;
	if (RecordID == 0) {
		std::fill(Stamp.begin(), Stamp.end(), 0u);
		RecordID = 1;
	}
}


void PathFailCache::Note_Adjacent(int slot, bool adjacent)
{
	if (Overflowed || Stamp[slot] != RecordID) {
		return;
	}
	PathFailCell & cell = Pending.Cells[Where[slot]];
	cell.AdjacentSeen = true;
	cell.AdjacentValue = adjacent;
}


void PathFailCache::Set_Context(int const (& context)[6])
{
	std::copy(std::begin(context), std::end(context), std::begin(Pending.Context));
}


void PathFailCache::Set_Closure(std::vector<std::pair<int, unsigned>> && terrain, std::vector<PathFailBlock> && blocks)
{
	Pending.HasClosure = true;
	Pending.Terrain = std::move(terrain);
	Pending.Blocks = std::move(blocks);
}


void PathFailCache::Abort_Record(void)
{
	Recording = false;
	Pending = PathFailEntry();
}


bool PathFailCache::Finish_Record(bool failed)
{
	bool stored = false;
	if (Recording && failed && Overflowed) {
		Pending.Cells.clear();
		Pending.Probes.clear();
	}
	Pending.HasExact = !Overflowed;
	if (Recording && failed && (Pending.HasExact || Pending.HasClosure)) {
		int const cells = (int)Pending.Cells.size() + (int)Pending.Blocks.size() / 2;
		std::unique_ptr<PathFailEntry> & slot = Entries[Hash(Pending.Key) % SLOTS];
		if (slot != nullptr) {
			TotalCells -= Weight(*slot);
			slot.reset();
		}
		if (TotalCells + cells <= CELL_BUDGET) {
			slot = std::make_unique<PathFailEntry>(std::move(Pending));
			TotalCells += cells;
			stored = true;
		}
	}
	Recording = false;
	Pending = PathFailEntry();
	return(stored);
}
