/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "missionobjectives.h"

#include "csf.h"
#include "dbgprint.h"
#include "globals.h"
#include "scenario.h"
#include "session.h"
#include "stimer.h"
#include "strutil.h"
#include "taction.h"
#include "tagtype.h"
#include "tevent.h"
#include "trigger.h"
#include "trigtype.h"
#include "vox.h"

#include <algorithm>
#include <string>


MissionObjectivesClass MissionObjectives;

// How long the end of a won mission lasts at most, from the trigger that starts it.
static constexpr int WIN_SECONDS = 60;


static bool Contains(std::vector<int> const & list, int value)
{
	return(std::find(list.begin(), list.end(), value) != list.end());
}


// Calls the function with each trigger type that an action of this one switches off for good or until it is enabled again.
template<class T>
static void For_Each_Switched_Off(TriggerTypeClass const * type, T const & function)
{
	for (TActionClass const * action = type->FirstAction; action != NULL; action = action->Next) {
		if ((action->Action == TACTION_DESTROY_TRIGGER || action->Action == TACTION_DISABLE_TRIGGER) && action->Trigger != NULL) {
			function(action->Trigger);
		} else if (action->Action == TACTION_DESTROY_TAG && action->Tag != NULL) {
			for (TriggerTypeClass const * linked = action->Tag->FirstTrigger; linked != NULL; linked = linked->LinkedTo) {
				function(linked);
			}
		}
	}
}


// Calls the function with each trigger type that an action of this one enables or springs.
template<class T>
static void For_Each_Switched_On(TriggerTypeClass const * type, T const & function)
{
	for (TActionClass const * action = type->FirstAction; action != NULL; action = action->Next) {
		if (action->Trigger != NULL && (action->Action == TACTION_FORCE_TRIGGER
			|| (action->Action == TACTION_ENABLE_TRIGGER && action->Trigger->Is_Enabled_At(Scen->Difficulty)))) {
			function(action->Trigger);
		}
	}
}


// The seconds a trigger waits once it is enabled, or nothing when it waits for more than time.
static std::optional<int> Seconds_Waited(TriggerTypeClass const * type)
{
	int seconds = 0;
	for (TEventClass const * event = type->FirstEvent; event != NULL; event = event->Next) {
		if (event->Event == TEVENT_TIME) {
			seconds = std::max(seconds, event->Data.Value);
		} else if (event->Event != TEVENT_ANY) {
			return(std::nullopt);
		}
	}
	return(seconds);
}


// Will this trigger win the mission within that many seconds, by itself or through triggers that it starts?
static bool Leads_To_Win(TriggerTypeClass const * type, int seconds, int depth = 5)
{
	for (TActionClass const * action = type->FirstAction; action != NULL; action = action->Next) {
		if (action->Action == TACTION_WIN || action->Action == TACTION_ANNOUNCE_WIN) {
			return(true);
		}
	}
	bool wins = false;
	if (depth > 0) {
		For_Each_Switched_On(type, [&](TriggerTypeClass const * next) {
			std::optional<int> const waited = Seconds_Waited(next);
			wins = wins || (waited.has_value() && *waited <= seconds && Leads_To_Win(next, seconds - *waited, depth - 1));
		});
	}
	return(wins);
}


// The position of the announcer's line that the action speaks, or -1 for another action.
static int Speech_Line(TActionClass const * action)
{
	if (action->Action != TACTION_PLAY_SPEECH) {
		return(-1);
	}
	return(action->Text[0] != '\0' ? Eva_Line(action->Text) : (int)action->Data.Speech);
}


void MissionObjectivesClass::Reset(bool is_start)
{
	IsRead = false;
	IsStart = is_start;
	WinFrame = -1;
	Sprung.clear();
	Texts.clear();
}


void MissionObjectivesClass::Note_Trigger(TriggerTypeClass const * type)
{
	if (Session.Type == GAME_NORMAL) {
		Sprung.push_back(type);
	}
}


// Collects the objectives from the messages of the mission's triggers.
void MissionObjectivesClass::Read_Mission(void)
{
	IsRead = true;

	std::vector<ObjectiveTextType> objectives;
	int reports = 0;
	for (int index = 0; index < TriggerTypes.Count(); index++) {
		TriggerTypeClass const * const type = TriggerTypes[index];
		TriggerTextType found;
		for (TActionClass const * action = type->FirstAction; action != NULL; action = action->Next) {
			if (Is_Objective_Eva_Line(Speech_Line(action)) && !found.Completion.has_value()) {
				found.Completion = ObjectiveTextType();
				found.Completion->IsSecondary = Upper(Eva_Line_Name(Speech_Line(action))).find("SECONDARY") != std::string::npos;
			}
			if (action->Action != TACTION_TEXT_TRIGGER || action->Text[0] == '\0') {
				continue;
			}
			std::string const message = StringTable.Find_UTF8(action->Text);
			if (std::optional<ObjectiveTextType> objective = Given_Objective(message)) {
				// A map may split a sentence over two messages.
				for (TActionClass const * next = action->Next; next != NULL; next = next->Next) {
					if (next->Action == TACTION_TEXT_TRIGGER) {
						std::string const rest = StringTable.Find_UTF8(next->Text);
						if (Is_Next_Text_Part(action->Text, next->Text) && !Given_Objective(rest) && !Completed_Objective(rest)) {
							objective->Text += " " + rest;
						}
						break;
					}
				}
				auto const place = std::find(objectives.begin(), objectives.end(), *objective);
				if (!Contains(found.Given, (int)(place - objectives.begin()))) {
					found.Given.push_back((int)(place - objectives.begin()));
				}
				if (place == objectives.end()) {
					objectives.push_back(*objective);
				}
			} else if (std::optional<ObjectiveTextType> const completion = Completed_Objective(message)) {
				found.Completion = completion;
			}
		}
		reports += found.Completion.has_value() ? 1 : 0;
		if (!found.Given.empty() || found.Completion.has_value()) {
			Texts[type] = found;
		}
	}
	DebugString("The mission has %d objectives and %d triggers that report one complete\n", (int)objectives.size(), reports);
	Tracker.Begin(std::move(objectives), reports > 0, IsStart);
}


MissionObjectivesClass::TriggerTextType const & MissionObjectivesClass::Text_Of(TriggerTypeClass const * type) const
{
	static TriggerTextType const nothing;
	auto const found = Texts.find(type);
	return(found != Texts.end() ? found->second : nothing);
}


// Is a trigger still waiting to show the objective, now or for the first time? One that waits for a local variable with the
// other value is not.
bool MissionObjectivesClass::Is_Message_Due(int objective) const
{
	for (int index = 0; index < Triggers.Count(); index++) {
		TriggerClass const * const trigger = Triggers[index];
		if (!trigger->IsEnabled || trigger->Is_Marked_To_Delete() || !Contains(Text_Of(trigger->Class).Given, objective)) {
			continue;
		}
		bool is_due = true;
		for (TEventClass const * event = trigger->Class->FirstEvent; event != NULL; event = event->Next) {
			if (event->Event == TEVENT_LOCAL_SET || event->Event == TEVENT_LOCAL_CLEAR) {
				bool value = false;
				Scen->Fetch_Local_Value(event->Data.Value, value);
				is_due = is_due && value == (event->Event == TEVENT_LOCAL_SET);
			}
		}
		if (is_due) {
			return(true);
		}
	}
	return(false);
}


// Does some trigger bring the left objective back as it switches the right one off?
bool MissionObjectivesClass::Take_Turns(int left, int right) const
{
	for (int index = 0; index < TriggerTypes.Count(); index++) {
		TriggerTypeClass const * const type = TriggerTypes[index];
		bool closes = false;
		For_Each_Switched_Off(type, [&](TriggerTypeClass const * other) {closes = closes || Contains(Text_Of(other).Given, right);});
		if (closes) {
			bool returns = Contains(Text_Of(type).Given, left);
			For_Each_Switched_On(type, [&](TriggerTypeClass const * other) {returns = returns || Contains(Text_Of(other).Given, left);});
			if (returns) {
				return(true);
			}
		}
	}
	return(false);
}


std::optional<ObjectiveTrackerClass::CompletedType> MissionObjectivesClass::Take_Completed(void)
{
	if (Sprung.empty()) {
		return(std::nullopt);
	}
	if (!IsRead) {
		Read_Mission();
	}

	ObjectiveTrackerClass::FrameType frame;
	frame.Frame = Frame;
	std::vector<int> returned;
	for (TriggerTypeClass const * type : Sprung) {
		TriggerTextType const & text = Text_Of(type);
		frame.Given.insert(frame.Given.end(), text.Given.begin(), text.Given.end());
		if (text.Completion.has_value()) {
			frame.Completions.push_back(*text.Completion);
		}
		For_Each_Switched_Off(type, [&](TriggerTypeClass const * other) {
			std::vector<int> const & given = Text_Of(other).Given;
			frame.Closed.insert(frame.Closed.end(), given.begin(), given.end());
		});
		For_Each_Switched_On(type, [&](TriggerTypeClass const * other) {
			std::vector<int> const & given = Text_Of(other).Given;
			returned.insert(returned.end(), given.begin(), given.end());
		});
	}
	std::erase_if(frame.Closed, [&](int index) {return(Contains(returned, index) || Contains(frame.Given, index));});

	if (std::any_of(Sprung.begin(), Sprung.end(), [](TriggerTypeClass const * type) {return(Leads_To_Win(type, WIN_SECONDS));})) {
		WinFrame = Frame;
	}
	Sprung.clear();
	bool const wins = WinFrame >= 0 && Frame - WinFrame <= WIN_SECONDS * TICKS_PER_SECOND;

	auto const completed = Tracker.Note(frame, [this](int earlier, int given) {
		return(Is_Message_Due(earlier) || Take_Turns(earlier, given));
	});
	if (completed.has_value()) {
		DebugString("Objective complete on frame %d: %d [%s]%s\n", Frame, completed->Number, completed->Text.c_str(), wins ? ", and the mission is won" : "");
	}
	return(wins ? std::nullopt : completed);
}
