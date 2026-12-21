/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Checks when a recorded failed path search is still valid: the generation, the terrain signature
// of every cell it read, the dirty flag, the adjacency answers, and the verdicts of dirty cells.
// A fake map of cell states stands in for the game. Needs no game data.

#include "pathfail.h"

#include <cstdio>
#include <map>

namespace {

int Failures = 0;
int Checked = 0;


void Check(bool condition, char const * what)
{
	Checked++;
	if (!condition) {
		Failures++;
		std::printf("FAIL: %s\n", what);
	}
}


PathFailKey Key(int from_x)
{
	PathFailKey key;
	key.FromX = from_x;
	key.FromY = 5;
	key.ToX = 20;
	key.ToY = 30;
	key.Type = 0x1234;
	key.Rtti = 3;
	key.Flags = 2;
	return(key);
}


// The map the fake search reads: cell states by slot, and the verdict of each dirty cell.
struct FakeMap {
	std::map<int, PathCellState> Cells;
	std::map<int, int> Verdicts;

	PathCellState State(int slot) const { return(Cells.at(slot)); }
	bool Replay(PathFailProbe const & probe) const { return(Verdicts.at(probe.Neighbor) == probe.Move); }
	bool Valid(PathFailEntry const & entry) const
	{
		return(PathFailCache::Is_Valid(entry, [this](int slot) { return(State(slot)); }, [this](PathFailProbe const & probe) { return(Replay(probe)); }));
	}
};


FakeMap Make_Map(void)
{
	FakeMap map;
	map.Cells[10] = {100, false, false};
	map.Cells[11] = {101, false, true};
	map.Cells[12] = {102, true, false};
	map.Verdicts[12] = 2;
	return(map);
}


// Records a search that read cells 10 to 12; cell 11 was asked whether objects stand around it,
// and cell 12 is dirty with one verdict.
void Record(PathFailCache & cache, FakeMap const & map, PathFailKey const & key, unsigned generation)
{
	cache.Begin_Record(key, generation);
	for (int slot = 10; slot <= 12; slot++) {
		PathFailCell const & cell = cache.Note_Cell(slot, [&]() { return(map.State(slot)); });
		if (cell.Dirty) {
			PathFailProbe probe;
			probe.Neighbor = slot;
			probe.Move = (signed char)map.Verdicts.at(slot);
			cache.Note_Probe(probe);
		}
	}
	cache.Note_Cell(11, []() { return(PathCellState()); });
	cache.Note_Adjacent(11, true);
	cache.Note_Log(PATHFAIL_LOG_REGULAR);
	Check(cache.Finish_Record(true), "a record of a failed search is stored");
}


void Test_Find_And_Generation(void)
{
	PathFailCache cache(64);
	FakeMap const map = Make_Map();
	Record(cache, map, Key(1), 7);
	PathFailEntry const * entry = cache.Find(Key(1), 7);
	Check(entry != NULL, "the entry is found under its generation");
	Check(entry != NULL && entry->Cells.size() == 3, "each cell is held once");
	Check(entry != NULL && entry->Probes.size() == 1, "only the dirty cell has a verdict");
	Check(entry != NULL && entry->Logs.size() == 1, "the log lines are held");
	Check(cache.Find(Key(1), 8) == NULL, "a new generation finds nothing");
	Check(cache.Find(Key(2), 7) == NULL, "another request finds nothing");
	Check(cache.Total_Cells() == 3, "the cell count is kept");
	cache.Erase(Key(1));
	Check(cache.Find(Key(1), 7) == NULL && cache.Total_Cells() == 0, "an erased entry is gone and its cells are given back");
}


void Test_Validity(void)
{
	PathFailCache cache(64);
	FakeMap map = Make_Map();
	Record(cache, map, Key(1), 1);
	PathFailEntry const & entry = *cache.Find(Key(1), 1);
	Check(map.Valid(entry), "an unchanged map is valid");

	FakeMap changed = map;
	changed.Cells[10].Sig++;
	Check(!changed.Valid(entry), "a terrain change in a clean cell invalidates");

	changed = map;
	changed.Cells[10].Dirty = true;
	changed.Verdicts[10] = 0;
	Check(!changed.Valid(entry), "a clean cell that gains an occupant invalidates");

	changed = map;
	changed.Cells[12].Dirty = false;
	Check(!changed.Valid(entry), "a dirty cell that empties invalidates");

	changed = map;
	changed.Cells[12].Sig++;
	Check(!changed.Valid(entry), "a terrain change in a dirty cell invalidates");

	changed = map;
	changed.Verdicts[12] = 7;
	Check(!changed.Valid(entry), "a changed verdict in a dirty cell invalidates");

	changed = map;
	changed.Cells[11].Adjacent = false;
	Check(!changed.Valid(entry), "a changed adjacency answer that the search read invalidates");

	changed = map;
	changed.Cells[10].Adjacent = true;
	Check(changed.Valid(entry), "an adjacency answer the search did not read does not");
}


void Test_Pending_And_Budget(void)
{
	PathFailCache cache(64);
	Check(!cache.Seen_Failure(Key(1), 1), "a request has not failed before its first failure");
	cache.Note_Failure(Key(1), 1);
	Check(cache.Seen_Failure(Key(1), 1), "a failed request is remembered");
	Check(!cache.Seen_Failure(Key(1), 2), "a new generation forgets it");
	cache.Forget_Failure(Key(1));
	Check(!cache.Seen_Failure(Key(1), 1), "a request that succeeded is forgotten");

	FakeMap const map = Make_Map();
	cache.Begin_Record(Key(3), 1);
	cache.Note_Cell(10, [&]() { return(map.State(10)); });
	Check(!cache.Finish_Record(false), "a record of a search that found a path is dropped");
	Check(cache.Find(Key(3), 1) == NULL, "nothing is stored for it");

	cache.Begin_Record(Key(4), 1);
	for (int slot = 0; slot < PathFailCache::MAX_CELLS + 5 && slot < 64; slot++) {
		cache.Note_Cell(slot, []() { return(PathCellState()); });
	}
	Check(cache.Finish_Record(true), "a small record is stored");

	PathFailCache big(PathFailCache::MAX_CELLS + 100);
	big.Begin_Record(Key(5), 1);
	for (int slot = 0; slot < PathFailCache::MAX_CELLS + 50; slot++) {
		big.Note_Cell(slot, []() { return(PathCellState()); });
	}
	Check(!big.Finish_Record(true), "a record over the cell limit and without a certificate is dropped");
}



// A certificate: the steps out of the reachable cells are blocked, one of them by a unit, and the
// terrain blocks it was found on keep their epochs.
void Test_Closure(void)
{
	std::map<int, unsigned> epochs = {{3, 10}, {4, 20}};
	std::map<int, bool> blocked = {{100, true}, {101, true}};
	auto epoch = [&](int block) { return(epochs.at(block)); };
	auto replay = [&](PathFailBlock const & block) { return(blocked.at(block.Neighbor)); };

	PathFailCache cache(64);
	cache.Begin_Record(Key(1), 1);
	PathFailBlock wall;
	wall.Neighbor = 100;
	PathFailBlock unit;
	unit.Neighbor = 101;
	unit.Dynamic = 1;
	cache.Set_Closure({{3, 10}, {4, 20}}, {wall, unit});
	Check(cache.Finish_Record(true), "a record with a certificate is stored");
	PathFailEntry const & entry = *cache.Find(Key(1), 1);
	Check(entry.HasClosure && entry.HasExact, "the entry holds both parts");
	Check(PathFailCache::Is_Closure_Valid(entry, epoch, replay), "a certificate on unchanged terrain with every step blocked holds");

	epochs[4]++;
	Check(!PathFailCache::Is_Closure_Valid(entry, epoch, replay), "a terrain change in a block it touches voids it");
	epochs[4]--;

	blocked[101] = false;
	Check(!PathFailCache::Is_Closure_Valid(entry, epoch, replay), "a blocked step that opens voids it");
	blocked[101] = true;
	Check(PathFailCache::Is_Closure_Valid(entry, epoch, replay), "and it holds again when the step is blocked again");

	int why = 0;
	blocked[100] = false;
	PathFailCache::Is_Closure_Valid(entry, epoch, replay, &why);
	Check(why == 2, "an opened terrain step is reported apart from an opened dynamic one");

	PathFailEntry none;
	Check(!PathFailCache::Is_Closure_Valid(none, epoch, replay), "an entry without a certificate never holds one");

	PathFailCache big(PathFailCache::MAX_CELLS + 100);
	big.Begin_Record(Key(6), 1);
	for (int slot = 0; slot < PathFailCache::MAX_CELLS + 50; slot++) {
		big.Note_Cell(slot, []() { return(PathCellState()); });
	}
	big.Set_Closure({{3, 10}}, {wall});
	Check(big.Finish_Record(true), "a record over the cell limit is kept by its certificate");
	PathFailEntry const & kept = *big.Find(Key(6), 1);
	Check(kept.HasClosure && !kept.HasExact && kept.Cells.empty(), "and holds no cells");

	PathFailCache proof_only(64);
	proof_only.Begin_Record(Key(7), 1);
	proof_only.Drop_Exact();
	proof_only.Note_Cell(5, []() { return(PathCellState()); });
	Check(!proof_only.Finish_Record(true), "a record without its cells and without a certificate is dropped");
	proof_only.Begin_Record(Key(7), 1);
	proof_only.Drop_Exact();
	proof_only.Note_Cell(5, []() { return(PathCellState()); });
	proof_only.Set_Closure({{3, 10}}, {wall});
	Check(proof_only.Finish_Record(true), "a record without its cells is kept by its certificate");
	PathFailEntry const & proof = *proof_only.Find(Key(7), 1);
	Check(proof.HasClosure && !proof.HasExact && proof.Cells.empty(), "and holds the certificate alone");
}

}


int main(void)
{
	Test_Find_And_Generation();
	Test_Validity();
	Test_Pending_And_Budget();
	Test_Closure();
	std::printf("%d checks, %d failures\n", Checked, Failures);
	return(Failures == 0 ? 0 : 1);
}
