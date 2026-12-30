/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

// What a team remembers between the script lines that Phobos adds.

#pragma once

#include "ftimer.h"
#include "timer.h"

#include <vector>


struct PhobosTeamState
{
	// A place in a script that the team left for a random one.
	struct PlaceType
	{
		int Script;		// The heap number of the script type.
		int Line;

		template<typename S>
		void Serialize(S & stream)
		{
			stream.Serialize(Script);
			stream.Serialize(Line);
		}
	};

	enum MoveEndType {
		MOVE_END_LEADER,	// The move ends when the leader is near the target.
		MOVE_END_ANY,
		MOVE_END_ALL,

		MOVE_END_COUNT
	};

	static constexpr int ENDLESS_TRIES = -1;

	// The seconds an attack or move line may wait for a target, or ENDLESS_TRIES.
	int WaitTries = 0;
	CDTimerClass<FrameTimerClass> WaitTimer;

	// How near the next move line has to bring the team, in cells, or 0 for the distance of the rules.
	int TargetDistance = 0;
	int MoveEnd = MOVE_END_LEADER;

	// The weight the team's AI trigger gains when a member next destroys the team's target.
	int WeightReward = 0;

	// A member has destroyed the team's target. A Phobos attack line clears it when it starts and when it reads it.
	bool IsTargetKilled = false;

	// The entry of the target list that a random attack or move line picked, or -1.
	int PickedType = -1;

	// The frames between two timed jumps, or 0 while there are none.
	int JumpDelay = 0;
	bool IsJumpToSameLine = false;
	CDTimerClass<FrameTimerClass> JumpTimer;

	std::vector<PlaceType> PlacesLeft;

	template<typename S>
	void Serialize(S & stream)
	{
		stream.Serialize(WaitTries);
		stream.Serialize(WaitTimer);
		stream.Serialize(TargetDistance);
		stream.Serialize(MoveEnd);
		stream.Serialize(WeightReward);
		stream.Serialize(IsTargetKilled);
		stream.Serialize(PickedType);
		stream.Serialize(JumpDelay);
		stream.Serialize(IsJumpToSameLine);
		stream.Serialize(JumpTimer);
		stream.Serialize(PlacesLeft);
	}
};
