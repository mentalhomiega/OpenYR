/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "objectives.h"

#include "strutil.h"
#include "utf8.h"

#include <algorithm>
#include <cctype>


// Frames at the normal 15 a second.
static constexpr int REPEAT_FRAMES = 30 * 15;
static constexpr int REPLACED_FRAMES = 60 * 15;


// Takes the word off the front of the text, without regard to case.
static bool Take_Word(std::string_view & text, std::string_view word)
{
	if (text.size() < word.size() || !Equals_No_Case(text.substr(0, word.size()), word)) {
		return(false);
	}
	text.remove_prefix(word.size());
	return(true);
}


static void Skip_Spaces(std::string_view & text)
{
	text.remove_prefix(std::min(text.find_first_not_of(TRIM_ISSPACE), text.size()));
}


// Takes "Objective" or "Objectives" and the numbers after it, as in "Objectives 1 & 2" or "Objective 1B".
static bool Take_Heading(std::string_view & text, std::vector<int> & numbers)
{
	if (!Take_Word(text, "Objective")) {
		return(false);
	}
	Take_Word(text, "s");
	bool in_number = false;
	while (!text.empty()) {
		char const letter = text.front();
		if (std::isdigit((unsigned char)letter)) {
			if (!in_number) {
				numbers.push_back(0);
			}
			if (numbers.back() < 1000) {
				numbers.back() = numbers.back() * 10 + (letter - '0');
			}
			in_number = true;
		} else {
			bool const is_part = in_number && std::string_view("ABCabc").find(letter) != std::string_view::npos;
			if (!is_part && std::string_view(" \t&,").find(letter) == std::string_view::npos) {
				break;
			}
			in_number = false;
		}
		text.remove_prefix(1);
	}
	return(true);
}


std::optional<ObjectiveTextType> Given_Objective(std::string_view message)
{
	ObjectiveTextType objective;
	Skip_Spaces(message);
	if (!Take_Heading(message, objective.Numbers) || !Take_Word(message, ":")) {
		return(std::nullopt);
	}
	objective.Text = Trimmed(message, TRIM_ISSPACE);
	if (objective.Text.empty()) {
		return(std::nullopt);
	}
	return(objective);
}


std::optional<ObjectiveTextType> Completed_Objective(std::string_view message)
{
	ObjectiveTextType objective;
	Skip_Spaces(message);

	// One word may stand in front, as in "Secondary Objective Complete".
	std::string_view text = message;
	if (!Take_Heading(text, objective.Numbers)) {
		std::size_t const word = message.find(' ');
		if (word == std::string_view::npos) {
			return(std::nullopt);
		}
		objective.IsSecondary = Equals_No_Case(message.substr(0, word), "Secondary");
		text = message.substr(word + 1);
		if (!Take_Heading(text, objective.Numbers)) {
			return(std::nullopt);
		}
	}
	if (!Take_Word(text, "is ")) {
		Take_Word(text, "has been ");
	}
	if (!Take_Word(text, "complete") && !Take_Word(text, "accomplished") && !Take_Word(text, "achieved")) {
		return(std::nullopt);
	}
	Take_Word(text, "d");
	objective.Text = Trimmed(text, " \t\r\n.!:-");
	return(objective);
}


bool Is_Next_Text_Part(std::string_view first, std::string_view second)
{
	return(first.size() >= 2 && first.size() == second.size() && first.back() == '1' && second.back() == '2'
		&& std::isalpha((unsigned char)first[first.size() - 2])
		&& Equals_No_Case(first.substr(0, first.size() - 1), second.substr(0, second.size() - 1)));
}


// Takes the words off the end of the text that point to something after them.
static std::string_view Trim_Loose_Words(std::string_view text)
{
	static constexpr std::string_view LOOSE[] = {"a", "an", "and", "at", "be", "before", "by", "can", "for", "from", "his", "in", "into", "is", "it", "its",
		"of", "on", "or", "our", "so", "that", "the", "their", "then", "to", "until", "with", "within", "&"};

	for (;;) {
		text = Trim_End_Chars(text, " ,;:-");
		std::size_t const space = text.rfind(' ');
		if (space == std::string_view::npos || std::none_of(std::begin(LOOSE), std::end(LOOSE), [&](std::string_view word) {return(Equals_No_Case(text.substr(space + 1), word));})) {
			return(text);
		}
		text = text.substr(0, space);
	}
}


std::string Objective_Save_Title(std::string_view mission, std::string_view objective, std::size_t room)
{
	// The length at which a name still fits the list of saved games.
	constexpr std::size_t LONGEST = 64;
	constexpr std::string_view MORE = "...";

	std::string text;
	for (char letter : objective) {
		bool const is_blank = (unsigned char)letter <= ' ';
		if (!is_blank) {
			text += letter;
		} else if (!text.empty() && text.back() != ' ') {
			text += ' ';
		}
	}
	text = Trimmed(text, " .");

	std::string title = std::string(mission) + " - ";
	std::size_t const limit = std::min(LONGEST, room > title.size() ? room - title.size() : 0);
	if (text.size() > limit) {
		std::size_t cut = limit > MORE.size() ? limit - MORE.size() : 0;
		std::size_t const space = text.rfind(' ', cut);
		cut = (space != std::string::npos && space > 0) ? space : UTF8::Boundary_Before(text.c_str(), cut);
		text = std::string(Trim_Loose_Words(std::string_view(text).substr(0, cut))) + std::string(MORE);
	}
	title += text;
	if (title.size() > room) {
		title.resize(UTF8::Boundary_Before(title.c_str(), room));
	}
	return(title);
}


void ObjectiveTrackerClass::Begin(std::vector<ObjectiveTextType> objectives, bool has_reports, bool is_start)
{
	List = std::move(objectives);
	States.assign(List.size(), StateType());
	HasReports = has_reports;
	IsStart = is_start;
	CompletedCount = 0;
	LastFrame = -1;
	LastIsImplied = false;
}


void ObjectiveTrackerClass::Note_Closed(FrameType const & frame)
{
	for (int index : frame.Closed) {
		States[index].ClosedFrame = frame.Frame;
	}
}


ObjectiveTrackerClass::CompletedType ObjectiveTrackerClass::Complete(int index, int frame)
{
	States[index].Completed = true;
	CompletedCount++;
	LastFrame = frame;
	return{List[index].Text, List[index].Numbers.empty() ? 0 : List[index].Numbers.front()};
}


// The objective in force that was given or closed last, or -1 when none was.
int ObjectiveTrackerClass::Latest(int StateType::* when) const
{
	int found = -1;
	for (int index = 0; index < (int)States.size(); index++) {
		StateType const & state = States[index];
		if (!state.Completed && state.*when >= 0
			&& (found < 0 || state.*when > States[found].*when || (state.*when == States[found].*when && state.GivenFrame > States[found].GivenFrame))) {
			found = index;
		}
	}
	return(found);
}


std::optional<ObjectiveTrackerClass::CompletedType> ObjectiveTrackerClass::Note_Report(FrameType const & frame, ObjectiveTextType const & report)
{
	int const age = LastFrame >= 0 ? frame.Frame - LastFrame : -1;
	bool const is_repeat = age >= 0 && age < REPEAT_FRAMES;
	int found = -1;

	if (!report.Numbers.empty()) {
		bool is_known = false;
		std::vector<int> open;
		for (int index = 0; index < (int)List.size(); index++) {
			bool const is_named = std::any_of(List[index].Numbers.begin(), List[index].Numbers.end(), [&report](int number) {
				return(std::find(report.Numbers.begin(), report.Numbers.end(), number) != report.Numbers.end());
			});
			is_known = is_known || is_named;
			if (is_named && !States[index].Completed) {
				open.push_back(index);
			}
		}
		if (is_known && open.empty() && is_repeat) {
			return(std::nullopt);
		}
		if (!open.empty()) {
			// A mission may give one number to several texts; the one shown last is meant.
			found = *std::max_element(open.begin(), open.end(), [this](int left, int right) {return(States[left].GivenFrame < States[right].GivenFrame);});
			CompletedType const completed = Complete(found, frame.Frame);
			for (int index : open) {
				States[index].Completed = States[index].Completed || States[index].GivenFrame >= 0;
			}
			LastIsImplied = false;
			return(completed);
		}
	}

	bool const is_closed_now = std::any_of(frame.Closed.begin(), frame.Closed.end(), [this](int index) {return(!States[index].Completed);});
	found = Latest(&StateType::ClosedFrame);
	if (!is_closed_now) {
		// Without a message switched off on this frame, a second report soon after the first is about the same objective.
		if (report.Numbers.empty() && (is_repeat || (LastIsImplied && age >= 0 && age < REPLACED_FRAMES))) {
			LastIsImplied = false;
			return(std::nullopt);
		}
		int const given = Latest(&StateType::GivenFrame);
		bool const is_closed = found >= 0 && frame.Frame - States[found].ClosedFrame < REPLACED_FRAMES;
		if (report.IsSecondary) {
			// The objective in force is the main one.
			found = is_closed ? found : -1;
		} else if (found < 0 || (given >= 0 && States[given].GivenFrame > States[found].ClosedFrame && !is_closed)) {
			found = given;
		}
	}
	LastIsImplied = false;
	if (found >= 0) {
		return(Complete(found, frame.Frame));
	}

	CompletedCount++;
	LastFrame = frame.Frame;
	int const count = IsStart ? CompletedCount : 0;
	return(CompletedType{report.Text, report.Numbers.empty() ? count : report.Numbers.front(), report.IsSecondary});
}


// May a new objective mean that this one is complete? Its message was switched off, or the mission never reports a completed
// objective and gave this one a while ago.
bool ObjectiveTrackerClass::Is_Replaceable(int index, FrameType const & frame) const
{
	StateType const & state = States[index];
	if (state.Completed || std::find(frame.Given.begin(), frame.Given.end(), index) != frame.Given.end()) {
		return(false);
	}
	return(state.ClosedFrame >= 0 || (!HasReports && state.GivenFrame >= 0 && frame.Frame - state.GivenFrame >= REPLACED_FRAMES));
}
