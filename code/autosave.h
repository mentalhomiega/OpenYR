/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <string>
#include <vector>

/*
 * Bookkeeping for the rotating automatic saves. Frames are handed in, so it holds no engine
 * state and can be judged without the game running.
 */
class AutosaveClass
{
	public:

		// One ring per kind of game. The client reads a slot back as a single digit.
		static constexpr int SLOT_COUNT = 5;

		// The frames in a second of the game at its normal speed.
		static constexpr int NORMAL_FRAMES_PER_SECOND = 15;

		enum class KindType {
			Campaign,
			Skirmish,
		};

		// An interval of zero or less turns automatic saves off. Frames is what a launch file gives, shared by every
		// machine of a network game. Minutes is the player's setting for a game of their own: real play time at the
		// speed the game runs, so the game speed does not change it. Minutes takes the place of frames while it is set.
		void Set_Interval(int frames);
		void Set_Interval_Minutes(int minutes);
		int Interval(void) const {return(IntervalFrames);}
		int Interval_Minutes(void) const {return(IntervalSeconds / 60);}

		// Counts the play time that passed up to this frame, at the number of frames the game runs each second. Call it each frame.
		void Tick(int frame, double frames_per_second);

		// The minutes the settings offer: 5, 10, 15 and 30, with zero for off.
		static constexpr int MINUTE_CHOICES[] = {5, 10, 15, 30};

		// The frames a match against other machines waits between timed saves, from its host's minutes and frame rate, and
		// whether a number of frames another machine sent is one; zero is none.
		static int Match_Interval(int minutes, unsigned int frames_per_second);
		static bool Match_Interval_Is_Valid(int frames);

		// The choice an interval of frames, as an older settings file wrote it, is nearest to at the game's normal 15 frames a second.
		static int Minutes_From_Frames(int frames);

		// Slots are counted from zero; one the ring does not hold starts the ring over.
		void Seed_Slots(int campaign, int skirmish);
		int Campaign_Slot(void) const {return(CampaignSlot);}
		int Skirmish_Slot(void) const {return(SkirmishSlot);}

		// Any completed save schedules from the frame it was written on, and drops an armed request.
		void Schedule(int frame);
		bool Is_Due(int frame) const;
		// Whether the interval of frames alone has run out, whatever the player's minutes say.
		bool Is_Due_On_Frame(int frame) const;
		void Arm(void);
		bool Take_Armed(void);

		// Answers the slot to write and moves the ring on, so a save records the slot after it.
		int Advance(KindType kind);

		// The game is the folder name of the total conversion being played, or empty for Yuri's Revenge with any other mods.
		static std::string File_Name(KindType kind, int slot, std::string const & game = std::string());

		// The slot to write first, given when each slot's file was written, with 0 for a slot that has none: the first free one,
		// or the one written longest ago.
		static int Oldest_Slot(std::vector<unsigned long long> const & written);

	private:

		static int Held_Slot(int slot);

		int IntervalFrames = 0;
		int IntervalSeconds = 0;
		double PlaySeconds = 0.0;
		int LastFrame = 0;
		int NextFrame = -1;
		bool IsArmed = false;
		int CampaignSlot = 0;
		int SkirmishSlot = 0;
};

// The file a quick save of one kind of game is written under and read back from. The game is as in AutosaveClass::File_Name.
std::string Quick_Save_File_Name(AutosaveClass::KindType kind, std::string const & game = std::string());

// The saves a mission makes when an objective is completed. Slots are counted from zero.
constexpr int OBJECTIVE_SAVE_SLOTS = 10;
std::string Objective_Save_File_Name(int slot, std::string const & game = std::string());

// Is this the file name of such a save, of any game?
bool Is_Objective_Save_File(char const * file_name);

// Multiplayer saves are numbered from zero in the pattern the client lists, a thousand at most.
constexpr int MULTIPLAYER_SAVE_SLOTS = 1000;
std::string Multiplayer_Save_File_Name(int slot);

// The slot a numbered multiplayer save's file name carries, or -1 for any other name.
int Multiplayer_Save_Slot(char const * file_name);
