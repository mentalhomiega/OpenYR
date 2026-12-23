/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "objectives.h"

#include <optional>
#include <unordered_map>
#include <vector>

class TriggerTypeClass;


/*
 * Watches the triggers of a campaign mission for completed objectives. It only reads the game: nothing here is saved, and
 * nothing the simulation uses is changed.
 */
class MissionObjectivesClass
{
	public:

		// Forgets the mission before this one. Call it when a mission starts, with is_start, and when a saved game is loaded.
		void Reset(bool is_start);

		// Records that a trigger of the type has sprung. TriggerClass::Spring calls it.
		void Note_Trigger(TriggerTypeClass const * type);

		// The objective the triggers of this frame completed, or nothing. Call it once, at the end of each frame. An objective
		// whose triggers go on to win the mission is not reported.
		std::optional<ObjectiveTrackerClass::CompletedType> Take_Completed(void);

	private:

		// What a trigger tells the player about objectives.
		struct TriggerTextType
		{
			std::vector<int> Given;
			std::optional<ObjectiveTextType> Completion;
		};

		void Read_Mission(void);
		TriggerTextType const & Text_Of(TriggerTypeClass const * type) const;
		bool Is_Message_Due(int objective) const;
		bool Take_Turns(int left, int right) const;

		bool IsRead = false;
		bool IsStart = true;
		int WinFrame = -1;
		std::vector<TriggerTypeClass const *> Sprung;
		std::unordered_map<TriggerTypeClass const *, TriggerTextType> Texts;
		ObjectiveTrackerClass Tracker;
};

extern MissionObjectivesClass MissionObjectives;
