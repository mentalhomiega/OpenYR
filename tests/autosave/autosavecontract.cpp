/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins the automatic-save ring a client relies on: the name each slot is written under, the
// order the slots turn in, what a launch file may seed, and when the next save falls due.

#include <cstdio>
#include <string>

#include "autosave.h"

namespace {

using KindType = AutosaveClass::KindType;

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-64s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}


std::string Next_Name(AutosaveClass & autosave, KindType kind)
{
	return(AutosaveClass::File_Name(kind, autosave.Advance(kind)));
}

}


int main(void)
{
	/*
	 * A fresh ring writes its first slot, named the way a client reads it back: the prefix, a
	 * single digit, and the save extension.
	 */
	{
		AutosaveClass autosave;

		Check(Next_Name(autosave, KindType::Campaign) == "AUTOSAVE1.SAV",
			"the first campaign autosave is slot one");
		Check(Next_Name(autosave, KindType::Skirmish) == "AUTOSAVE_SKIRMISH1.SAV",
			"a skirmish autosave keeps the prefix a client files by");
	}

	/*
	 * The ring turns through its five slots and starts over, and each ring turns alone.
	 */
	{
		AutosaveClass autosave;
		std::string names;

		for (int index = 0; index <= AutosaveClass::SLOT_COUNT; index++) {
			names += Next_Name(autosave, KindType::Campaign) + " ";
		}

		Check(names == "AUTOSAVE1.SAV AUTOSAVE2.SAV AUTOSAVE3.SAV AUTOSAVE4.SAV AUTOSAVE5.SAV AUTOSAVE1.SAV ",
			"the campaign slots turn in order and start over");
		Check(autosave.Campaign_Slot() == 1, "a save records the slot that follows the one written");
		Check(autosave.Skirmish_Slot() == 0, "turning the campaign ring leaves the skirmish ring alone");
	}

	/*
	 * A launch file seeds where each ring continues from, and a slot the ring does not hold
	 * starts it over rather than naming a file outside the ring.
	 */
	{
		AutosaveClass autosave;

		autosave.Seed_Slots(4, 2);
		Check(Next_Name(autosave, KindType::Campaign) == "AUTOSAVE5.SAV" &&
			Next_Name(autosave, KindType::Campaign) == "AUTOSAVE1.SAV",
			"a seeded campaign ring continues from the slot named");
		Check(Next_Name(autosave, KindType::Skirmish) == "AUTOSAVE_SKIRMISH3.SAV",
			"a seeded skirmish ring continues from its own slot");

		autosave.Seed_Slots(-2, AutosaveClass::SLOT_COUNT);
		Check(autosave.Campaign_Slot() == 0 && autosave.Skirmish_Slot() == 0,
			"a seed the ring does not hold starts it over");
	}

	/*
	 * A save falls due one interval after the last one was scheduled, is armed once, and is
	 * pushed a full interval out by any save that completes in between.
	 */
	{
		AutosaveClass autosave;

		autosave.Schedule(100);
		Check(!autosave.Is_Due(100000), "no interval means no save ever falls due");

		autosave.Set_Interval(300);
		autosave.Schedule(100);
		Check(!autosave.Is_Due(399) && autosave.Is_Due(400) && autosave.Is_Due(401),
			"a save falls due one interval after it was scheduled");

		autosave.Arm();
		Check(!autosave.Is_Due(400), "an armed request is not due again");
		Check(autosave.Take_Armed() && !autosave.Take_Armed(), "an armed request is taken once");

		autosave.Arm();
		autosave.Schedule(400);
		Check(!autosave.Take_Armed(), "a completed save drops an armed request");
		Check(!autosave.Is_Due(699) && autosave.Is_Due(700),
			"a completed save pushes the next one a full interval out");

		autosave.Set_Interval(0);
		autosave.Schedule(700);
		Check(!autosave.Is_Due(100000), "turning the interval off stops the saves");

		autosave.Set_Interval(-5);
		Check(autosave.Interval() == 0, "an interval below zero is off");

		autosave.Arm();
		autosave.Arm();
		Check(autosave.Take_Armed() && !autosave.Take_Armed(),
			"explicit requests coalesce with the timed interval disabled");
		Check(!autosave.Is_Due(100000), "an explicit request does not enable timed saves");
	}

	/*
	 * An interval in minutes is play time: the speed the game runs at does not change it, and an older
	 * settings file's frames come to the nearest choice in minutes at the normal 15 frames a second.
	 */
	{
		Check(AutosaveClass::Minutes_From_Frames(10800) == 10 && AutosaveClass::Minutes_From_Frames(5400) == 5
				&& AutosaveClass::Minutes_From_Frames(21600) == 30, "the old frame choices come to 5, 10 and 30 minutes");
		Check(AutosaveClass::Minutes_From_Frames(13500) == 15 && AutosaveClass::Minutes_From_Frames(100000) == 30 && AutosaveClass::Minutes_From_Frames(1) == 5, "any other frame count comes to the nearest choice");
		Check(AutosaveClass::Minutes_From_Frames(0) == 0 && AutosaveClass::Minutes_From_Frames(-3) == 0, "no frames, or less, is off");

		AutosaveClass autosave;
		autosave.Set_Interval_Minutes(1);
		autosave.Schedule(0);
		// Thirty seconds at 15 frames a second, then 29 at 60 frames a second: 59 seconds of play.
		autosave.Tick(450, 15.0);
		autosave.Tick(450 + 29 * 60, 60.0);
		Check(!autosave.Is_Due(450 + 29 * 60), "59 seconds of play, at whatever speeds, is not yet due");
		autosave.Tick(450 + 30 * 60, 60.0);
		Check(autosave.Is_Due(450 + 30 * 60), "60 seconds of play is due");

		autosave.Schedule(5000);
		Check(!autosave.Is_Due(5000), "a save starts the count again");
		autosave.Set_Interval_Minutes(0);
		autosave.Set_Interval(100);
		autosave.Schedule(5000);
		Check(!autosave.Is_Due(5099) && autosave.Is_Due(5100), "with no minutes, a launch file's frames count as before");
	}

	/*
	 * Multiplayer saves are numbered in the pattern the client lists.
	 */
	{
		Check(Multiplayer_Save_File_Name(0) == "SVGM_000.NET", "the first multiplayer save is SVGM_000.NET");
		Check(Multiplayer_Save_File_Name(MULTIPLAYER_SAVE_SLOTS - 1) == "SVGM_999.NET", "the last multiplayer save is SVGM_999.NET");
		Check(Multiplayer_Save_Slot("SVGM_007.NET") == 7, "a numbered name yields its slot");
		Check(Multiplayer_Save_Slot("svgm_007.net") == 7, "the pattern is matched in any case");
		Check(Multiplayer_Save_Slot("SAVEGAME.NET") == -1, "the old fixed name is not a slot");
		Check(Multiplayer_Save_Slot("SVGM_00A.NET") == -1, "a non-digit is refused");
		Check(Multiplayer_Save_Slot("SVGM_0007.NET") == -1, "four digits are refused");
		Check(Multiplayer_Save_Slot("SVGM_007.SAV") == -1, "another extension is refused");
		Check(Multiplayer_Save_Slot("") == -1 && Multiplayer_Save_Slot(nullptr) == -1, "an empty or null name is refused");
	}

	/*
	 * A quick save keeps one file per kind of game, so a skirmish never writes over a campaign.
	 */
	Check(Quick_Save_File_Name(KindType::Campaign) == "QUICKSAVE.SAV",
		"the campaign quick save has one fixed name");
	Check(Quick_Save_File_Name(KindType::Skirmish) == "QUICKSAVE_SKIRMISH.SAV",
		"the skirmish quick save keeps a file of its own");

	/*
	 * A total conversion has files of its own, so its saves and those of Yuri's Revenge never replace each other.
	 */
	Check(AutosaveClass::File_Name(KindType::Campaign, 0, "MentalOmega") == "AUTOSAVE1_MentalOmega.SAV"
			&& AutosaveClass::File_Name(KindType::Skirmish, 4, "MentalOmega") == "AUTOSAVE_SKIRMISH5_MentalOmega.SAV",
		"a total conversion's autosaves carry its name");
	Check(Quick_Save_File_Name(KindType::Campaign, "MentalOmega") == "QUICKSAVE_MentalOmega.SAV"
			&& Quick_Save_File_Name(KindType::Skirmish, "MentalOmega") == "QUICKSAVE_SKIRMISH_MentalOmega.SAV",
		"a total conversion's quick saves carry its name");

	/*
	 * The first timed save after the program starts takes a free slot, or the one written longest ago.
	 */
	Check(Objective_Save_File_Name(0) == "OBJECTIVE1.SAV" && Objective_Save_File_Name(9, "MentalOmega") == "OBJECTIVE10_MentalOmega.SAV",
		"an objective save has files of its own, and each total conversion too");
	Check(Is_Objective_Save_File("OBJECTIVE1.SAV") && Is_Objective_Save_File("objective10_MentalOmega.SAV"), "an objective save is known by its file name");
	Check(!Is_Objective_Save_File("OBJECTIVE.SAV") && !Is_Objective_Save_File("OBJECTIVES1.SAV") && !Is_Objective_Save_File("AUTOSAVE1.SAV")
			&& !Is_Objective_Save_File(""), "a save the player named is not one");
	Check(AutosaveClass::Oldest_Slot({0, 0, 0, 0, 0}) == 0, "with no autosaves the ring starts at slot one");
	Check(AutosaveClass::Oldest_Slot({30, 40, 0, 0, 0}) == 2, "a free slot is taken before any file is replaced");
	Check(AutosaveClass::Oldest_Slot({60, 70, 30, 40, 50}) == 2, "a full ring goes on at the oldest file");

	/*
	 * A match against other machines counts frames, and a player's own minutes cannot make one of them save early.
	 */
	Check(AutosaveClass::Match_Interval(10, 60) == 36000 && AutosaveClass::Match_Interval(10, 10) == 6000,
		"a match's interval follows its game speed");
	Check(AutosaveClass::Match_Interval(0, 60) == 0 && AutosaveClass::Match_Interval(-5, 60) == 0, "a host without timed saves sends none");
	Check(AutosaveClass::Match_Interval_Is_Valid(0) && AutosaveClass::Match_Interval_Is_Valid(AutosaveClass::Match_Interval(1, 10))
			&& AutosaveClass::Match_Interval_Is_Valid(AutosaveClass::Match_Interval(100000, 60)), "every interval a host sends is accepted");
	Check(!AutosaveClass::Match_Interval_Is_Valid(-1) && !AutosaveClass::Match_Interval_Is_Valid(1) && !AutosaveClass::Match_Interval_Is_Valid(0x7FFFFFFF),
		"an interval no host sends is refused");
	{
		AutosaveClass autosave;
		autosave.Set_Interval_Minutes(1);
		autosave.Set_Interval(1000);
		autosave.Schedule(0);
		autosave.Tick(900, 1.0);
		Check(autosave.Is_Due(900) && !autosave.Is_Due_On_Frame(900) && autosave.Is_Due_On_Frame(1000), "the frame count is not moved by the player's minutes");
	}

	std::printf("\n%s\n", Failures == 0 ? "PASSED" : "FAILED");
	return(Failures == 0 ? 0 : 1);
}
