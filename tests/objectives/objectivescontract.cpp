/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins how a mission's messages are read as objectives, which objective a mission's triggers complete, and how the save made
// for it is named.

#include <cstdio>
#include <string>
#include <vector>

#include "objectives.h"

namespace {

using FrameType = ObjectiveTrackerClass::FrameType;

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-88s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}


std::string Given(char const * message)
{
	std::optional<ObjectiveTextType> const objective = Given_Objective(message);
	if (!objective.has_value()) {
		return("no");
	}
	std::string text;
	for (int number : objective->Numbers) {
		text += std::to_string(number) + " ";
	}
	return(text + objective->Text);
}


std::string Completed(char const * message)
{
	std::optional<ObjectiveTextType> const objective = Completed_Objective(message);
	if (!objective.has_value()) {
		return("no");
	}
	std::string text = "yes";
	for (int number : objective->Numbers) {
		text += " " + std::to_string(number);
	}
	return(text + (objective->Text.empty() ? "" : ": ") + objective->Text);
}


// A tracker of a mission with three objectives, and the name of what a frame completes: its text, or its number.
class MissionType
{
	public:
		explicit MissionType(bool has_reports = true, bool is_start = true)
		{
			Tracker.Begin({{{1}, "One"}, {{2}, "Two"}, {{3}, "Three"}}, has_reports, is_start);
		}

		std::string Note(FrameType const & frame)
		{
			auto const completed = Tracker.Note(frame, [this](int index, int) {return(index == Open);});
			if (!completed.has_value()) {
				return("");
			}
			return(completed->Text.empty() ? "#" + std::to_string(completed->Number) : completed->Text);
		}

		// The objective whose message is still due.
		int Open = -1;

	private:
		ObjectiveTrackerClass Tracker;
};

ObjectiveTextType const REPORT;

}


int main(void)
{
	Check(Given("Objective 2: Destroy the Psychic Beacon.") == "2 Destroy the Psychic Beacon.", "a numbered objective");
	Check(Given("Objective: Take Romanov to the airport") == "Take Romanov to the airport", "an objective without a number");
	Check(Given("Objectives 1 & 2: Protect Yuri") == "1 2 Protect Yuri", "two objectives in one message");
	Check(Given("Objective 1B: Destroy the Coal Plants") == "1 Destroy the Coal Plants", "a number with a letter");
	Check(Given("Tanya: Objective 1: go") == "no" && Given("Objective 1:") == "no" && Given("Objective 1 Complete") == "no" && Given("") == "no",
		"other messages give no objective");

	Check(Completed("Objective complete.") == "yes", "a report without a number");
	Check(Completed("Objective 2 Accomplished") == "yes 2", "a report with a number");
	Check(Completed("Secondary Objective Complete") == "yes", "a report with a word in front");
	Check(Completed("Objective 1 completed. Reinforcements have arrived.") == "yes 1: Reinforcements have arrived", "the words after a report");
	Check(Completed("Objective 2: Complete the bridge") == "no" && Completed("Complete the objective") == "no" && Completed("Objective") == "no",
		"other messages report nothing");

	Check(Is_Next_Text_Part("TXT:All06a1", "TXT:All06a2") && !Is_Next_Text_Part("TXT:All0601", "TXT:All0602") && !Is_Next_Text_Part("A1", "B2")
			&& !Is_Next_Text_Part("", ""), "the two halves of a split message");

	Check(Objective_Save_Title("Allied 1", "Destroy the\nPsychic  Beacon.", 127) == "Allied 1 - Destroy the Psychic Beacon", "a name has no line break and no full stop");
	Check(Objective_Save_Title("Soviet 4", "Destroy Yuri's base around the airport so Romanov can be safely evacuated", 127)
			== "Soviet 4 - Destroy Yuri's base around the airport so Romanov...", "a long name is cut at a word that can end it");
	Check(Objective_Save_Title("Allied 1", "", 127) == "Allied 1 - ", "no objective leaves the start every name of the mission has");
	Check(Objective_Save_Title(std::string(100, 'x'), "Destroy the Psychic Beacon", 127).size() <= 127
			&& Objective_Save_Title(std::string(200, 'x'), "Destroy the Psychic Beacon", 127).size() <= 127, "a name never passes its room");
	Check(Objective_Save_Title("A", "\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9", 13) == "A - \xC3\xA9\xC3\xA9\xC3\xA9...", "a letter of two bytes is not split");

	{
		MissionType mission;
		mission.Note({0, {0, 1}, {}, {}});
		Check(mission.Note({100, {}, {0}, {REPORT}}) == "One", "a report names the objective whose message is switched off with it");
		Check(mission.Note({160, {}, {}, {REPORT}}) == "", "a second report soon after is about the same objective");
		Check(mission.Note({200, {}, {1}, {REPORT}}) == "Two", "an objective completed soon after another is still told apart");
	}
	{
		MissionType mission;
		mission.Note({0, {0, 1}, {}, {}});
		mission.Note({100, {}, {1}, {}});
		Check(mission.Note({175, {2}, {}, {REPORT}}) == "Two", "a report names the objective whose message was switched off before");
	}
	{
		MissionType mission;
		mission.Note({0, {0}, {}, {}});
		mission.Note({1000, {1}, {}, {}});
		Check(mission.Note({3000, {}, {}, {REPORT}}) == "Two", "without a message switched off, the objective given last is meant");
		Check(mission.Note({4000, {}, {}, {REPORT}}) == "One", "then the one before it");
		Check(mission.Note({5000, {}, {}, {REPORT}}) == "#3", "with none left, the completed objectives are counted");
	}
	{
		MissionType mission;
		mission.Note({0, {0, 1}, {}, {}});
		Check(mission.Note({500, {}, {}, {{{1}, ""}}}) == "One", "a number in the report names its objective");
		Check(mission.Note({560, {}, {}, {{{1}, ""}}}) == "", "the same number soon after is the same objective");
		Check(mission.Note({700, {}, {}, {{{7}, ""}}}) == "Two" , "a number the mission never gave falls back to the objective in force");
	}
	{
		MissionType mission;
		mission.Note({0, {0}, {}, {}});
		Check(mission.Note({500, {}, {}, {{{}, "", true}}}) == "#1", "a secondary objective is not the one in force");
		Check(mission.Note({1000, {}, {0}, {{{}, "", true}}}) == "One", "unless its message is switched off");
	}
	{
		MissionType mission(true, false);
		Check(mission.Note({9000, {}, {}, {REPORT}}) == "#0", "after a load an unnamed objective has no number");
		Check(mission.Note({9900, {}, {}, {{{3}, ""}}}) == "Three", "after a load a numbered report is still named");
	}
	{
		MissionType mission(false);
		mission.Note({0, {0}, {}, {}});
		Check(mission.Note({1000, {1}, {}, {}}) == "One", "in a mission without reports a new objective completes the earlier one");
		Check(mission.Note({1300, {2}, {}, {}}) == "", "two objectives given together are both in force");
		mission.Open = 1;
		Check(mission.Note({1400, {1}, {}, {}}) == "", "a repeated message completes nothing");
	}
	{
		MissionType mission(false);
		mission.Note({0, {0}, {}, {}});
		mission.Open = 0;
		Check(mission.Note({5000, {1}, {}, {}}) == "", "an objective whose message is still due is not complete");
	}
	{
		MissionType mission;
		mission.Note({0, {0}, {}, {}});
		Check(mission.Note({5000, {1}, {}, {}}) == "", "a mission that reports its objectives is waited for");
		mission.Note({6000, {}, {0}, {}});
		Check(mission.Note({6100, {2}, {}, {}}) == "One", "unless the objective's message was switched off");
		Check(mission.Note({6200, {}, {}, {REPORT}}) == "", "a late report about it is not a second objective");
	}

	std::printf("\n%s\n", Failures == 0 ? "PASSED" : "FAILED");
	return(Failures == 0 ? 0 : 1);
}
