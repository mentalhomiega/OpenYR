/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <vector>

/*
 * The saved games of one network match, as the lockstep made them. Every machine asks for the same saves on the same frames, so
 * the list is the same everywhere, but a machine can fail to write a file and a player can load one while another machine is a
 * few frames behind. A save is therefore named by the frame and the checksum of the state it holds, and by its file only here.
 */
struct MatchSaveIDType
{
	int Frame;					// 0 names no save: nothing is saved before the first frame has run.
	unsigned int Checksum;

	bool Is_Known(void) const {return(Frame > 0);}
	bool operator==(MatchSaveIDType const &) const = default;
};


// The saves a machine tells the others it holds while the match is out of sync: the newest ones.
constexpr int MATCH_SAVES_ANNOUNCED = 16;


struct MatchSaveType
{
	int Slot = -1;
	MatchSaveIDType ID = {};	// Unknown for a file that an earlier run of the match left.
	bool Timed = false;
	bool Written = false;		// This machine has the file.
	bool Agreed = false;		// Every player reported this state's checksum, or a later one of the same match.
};


class MatchSavesClass
{
	public:

		// Fewer than two would write over the only save that every player is known to agree on.
		static constexpr int MINIMUM_KEPT = 2;

		// Begins a match that keeps that many timed saves, or every one when it is zero, beside the files already in the folder.
		void Begin(int keep, std::vector<int> const & slots_present);

		int Kept(void) const {return(Keep);}

		// The slot of a save made on this frame. One timed save more than the number kept stays in the folder, because another
		// machine may be a few frames behind and still offer it; the save after that takes the slot of the oldest timed one.
		int Add(int frame, bool timed);

		void Set_Written(int slot, bool written);

		// The checksum of the state a frame began with, which is the state a save made on it holds.
		void Note_Checksum(int frame, unsigned int checksum);

		// Every player's checksum matched up to this frame.
		void Agree(int frame);

		// The master says every player agreed on this save, which a machine a few frames behind cannot know yet.
		void Agree_On(MatchSaveIDType const & id);

		// Forgets the saves that no agreement covers and returns their slots, so their files can go too.
		std::vector<int> Drop_Unagreed(void);

		void Drop(int slot);

		// The saves this machine can load with the others, newest first.
		std::vector<MatchSaveType> Loadable(void) const;

		MatchSaveType const * Find(int slot) const;
		MatchSaveType const * Find(MatchSaveIDType const & id) const;

	private:

		int Free_Slot(void) const;

		int Keep = 0;
		std::vector<MatchSaveType> Saves;	// Oldest first.
};
