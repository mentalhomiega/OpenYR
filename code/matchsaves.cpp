/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "matchsaves.h"

#include "autosave.h"

#include <algorithm>


void MatchSavesClass::Begin(int keep, std::vector<int> const & slots_present)
{
	Keep = keep > 0 ? std::max(keep, MINIMUM_KEPT) : 0;
	Saves.clear();
	for (int slot : slots_present) {
		Saves.push_back(MatchSaveType{.Slot = slot, .Written = true, .Agreed = true});
	}
}


int MatchSavesClass::Free_Slot(void) const
{
	for (int slot = 0; slot < MULTIPLAYER_SAVE_SLOTS; slot++) {
		if (Find(slot) == nullptr) {
			return(slot);
		}
	}
	return(MULTIPLAYER_SAVE_SLOTS - 1);
}


int MatchSavesClass::Add(int frame, bool timed)
{
	int slot = -1;
	if (timed && Keep > 0) {
		auto const is_timed = [](MatchSaveType const & save) {return(save.Timed);};
		if (std::count_if(Saves.begin(), Saves.end(), is_timed) > Keep) {
			slot = std::find_if(Saves.begin(), Saves.end(), is_timed)->Slot;
		}
	}
	if (slot < 0) {
		slot = Free_Slot();
	}
	Drop(slot);
	Saves.push_back(MatchSaveType{.Slot = slot, .ID = {.Frame = frame, .Checksum = 0}, .Timed = timed});
	return(slot);
}


void MatchSavesClass::Set_Written(int slot, bool written)
{
	for (MatchSaveType & save : Saves) {
		if (save.Slot == slot) {
			save.Written = written;
		}
	}
}


void MatchSavesClass::Note_Checksum(int frame, unsigned int checksum)
{
	// A load can bring the match back to a frame an agreed save already holds, and that save keeps its own checksum.
	for (MatchSaveType & save : Saves) {
		if (!save.Agreed && save.ID.Frame == frame) {
			save.ID.Checksum = checksum;
		}
	}
}


void MatchSavesClass::Agree(int frame)
{
	for (MatchSaveType & save : Saves) {
		save.Agreed = save.Agreed || save.ID.Frame <= frame;
	}
}


void MatchSavesClass::Agree_On(MatchSaveIDType const & id)
{
	for (MatchSaveType & save : Saves) {
		save.Agreed = save.Agreed || (id.Is_Known() && save.ID == id);
	}
}


std::vector<int> MatchSavesClass::Drop_Unagreed(void)
{
	std::vector<int> slots;
	for (MatchSaveType const & save : Saves) {
		if (!save.Agreed) {
			slots.push_back(save.Slot);
		}
	}
	for (int slot : slots) {
		Drop(slot);
	}
	return(slots);
}


void MatchSavesClass::Drop(int slot)
{
	std::erase_if(Saves, [slot](MatchSaveType const & save) {return(save.Slot == slot);});
}


std::vector<MatchSaveType> MatchSavesClass::Loadable(void) const
{
	std::vector<MatchSaveType> loadable;
	int timed = 0;
	for (auto save = Saves.rbegin(); save != Saves.rend(); ++save) {
		timed += save->Timed ? 1 : 0;
		if (save->Written && save->Agreed && !(save->Timed && Keep > 0 && timed > Keep)) {
			loadable.push_back(*save);
		}
	}
	return(loadable);
}


MatchSaveType const * MatchSavesClass::Find(int slot) const
{
	auto const found = std::find_if(Saves.begin(), Saves.end(), [slot](MatchSaveType const & save) {return(save.Slot == slot);});
	return(found != Saves.end() ? &*found : nullptr);
}


MatchSaveType const * MatchSavesClass::Find(MatchSaveIDType const & id) const
{
	auto const found = std::find_if(Saves.begin(), Saves.end(),
		[&id](MatchSaveType const & save) {return(id.Is_Known() && save.ID == id);});
	return(found != Saves.end() ? &*found : nullptr);
}
