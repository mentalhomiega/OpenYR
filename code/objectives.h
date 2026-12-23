/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>


// What a mission's message says about an objective. The numbers are those the mission gives it, or none. Only a report can be
// about a secondary objective.
struct ObjectiveTextType
{
	std::vector<int> Numbers;
	std::string Text;
	bool IsSecondary = false;

	bool operator==(ObjectiveTextType const & that) const = default;
};

// The objective a message such as "Objective 2: Destroy the Psychic Beacon." gives, or nothing for any other message.
std::optional<ObjectiveTextType> Given_Objective(std::string_view message);

// The objective a message such as "Objective 2 complete." reports, with the words that follow the report as its text.
std::optional<ObjectiveTextType> Completed_Objective(std::string_view message);

// Is the second message label the next part of the text the first one starts, as All06a1 and All06a2 are?
bool Is_Next_Text_Part(std::string_view first, std::string_view second);

// Joins the name of a mission and that of an objective into a save's description of at most room bytes. The objective loses
// its line breaks and its full stop, and is shortened at a word.
std::string Objective_Save_Title(std::string_view mission, std::string_view objective, std::size_t room);


/*
 * Works out which objective a mission's triggers complete. A mission keeps no list of objectives, so the evidence is what
 * its triggers show, announce and switch off. Nothing here reads the engine, and nothing is saved: after a load it goes by
 * the mission's texts and by what happens from then on.
 */
class ObjectiveTrackerClass
{
	public:

		// What the triggers that sprang on one frame did. Objectives are named by their place in the mission's list.
		struct FrameType
		{
			int Frame = 0;
			std::vector<int> Given;                     // shown to the player
			std::vector<int> Closed;                    // their repeated message was switched off and not on again
			std::vector<ObjectiveTextType> Completions; // the reports of a completed objective
		};

		// A completed objective. Without a text it is known by its number, and without a number not at all.
		struct CompletedType
		{
			std::string Text;
			int Number = 0;
			bool IsSecondary = false;
		};

		// Starts over with the objectives a mission's messages give. A mission with reports is one whose triggers announce a
		// completed objective; is_start is false for a loaded game, whose earlier objectives are not known.
		void Begin(std::vector<ObjectiveTextType> objectives, bool has_reports, bool is_start);

		std::vector<ObjectiveTextType> const & Objectives(void) const {return(List);}

		// The objective the frame completed, or nothing. Is_open answers whether an objective is still in force, given its
		// place and that of the new one: its message is still due, or the two take turns.
		template<class T>
		std::optional<CompletedType> Note(FrameType const & frame, T const & is_open)
		{
			Note_Closed(frame);
			std::optional<CompletedType> completed;
			for (ObjectiveTextType const & report : frame.Completions) {
				if (std::optional<CompletedType> const found = Note_Report(frame, report)) {
					completed = found;
				}
			}
			for (int given : frame.Given) {
				if (States[given].GivenFrame >= 0) {
					continue;
				}
				if (frame.Completions.empty() && !States[given].Completed) {
					int const earlier = Replaced_Objective(frame, [&](int index) {return(is_open(index, given));});
					if (earlier >= 0) {
						LastIsImplied = true;
						completed = Complete(earlier, frame.Frame);
					}
				}
			}
			for (int given : frame.Given) {
				if (States[given].GivenFrame < 0) {
					States[given].GivenFrame = frame.Frame;
				}
			}
			return(completed);
		}

	private:

		struct StateType
		{
			int GivenFrame = -1;
			int ClosedFrame = -1;
			bool Completed = false;
		};

		void Note_Closed(FrameType const & frame);
		std::optional<CompletedType> Note_Report(FrameType const & frame, ObjectiveTextType const & report);
		CompletedType Complete(int index, int frame);
		int Latest(int StateType::* when) const;
		bool Is_Replaceable(int index, FrameType const & frame) const;

		template<class T>
		int Replaced_Objective(FrameType const & frame, T const & is_open) const
		{
			int found = -1;
			for (int index = 0; index < (int)States.size(); index++) {
				if (Is_Replaceable(index, frame) && !is_open(index) && (found < 0 || States[index].GivenFrame >= States[found].GivenFrame)) {
					found = index;
				}
			}
			return(found);
		}

		std::vector<ObjectiveTextType> List;
		std::vector<StateType> States;
		bool HasReports = false;
		bool IsStart = true;
		int CompletedCount = 0;
		int LastFrame = -1;
		bool LastIsImplied = false;
};
