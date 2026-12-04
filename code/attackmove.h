/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once


// The attack-move keys of a techno type (Phobos). Aggressive and UpdateTarget are 1 or 0 when set and -1 for the [General]
// value; a targeting delay is in frames, -1 for the [General] value.
struct AttackMoveRules
{
	int Aggressive = -1;
	int UpdateTarget = -1;
	bool IsFollow = false;
	bool IsFollowIncludeAir = false;
	bool IsFollowIfMindControlIsFull = false;
	int AITargetingDelay = -1;
	int PlayerTargetingDelay = -1;

	// ApproachTarget.StopWhenInRange (also read as AttackMove.StopWhenTargetAcquired): 1 or 0 when set, -1 for the [General] value.
	int ApproachStopWhenInRange = -1;

	// ApproachTarget.PursuitTarget (also read as AttackMove.PursuitTarget): approach the target itself, not a spot at weapon range.
	bool IsApproachPursuit = false;

	template<class STREAM>
	void Serialize(STREAM & stream)
	{
		stream.Serialize(Aggressive);
		stream.Serialize(UpdateTarget);
		stream.Serialize(IsFollow);
		stream.Serialize(IsFollowIncludeAir);
		stream.Serialize(IsFollowIfMindControlIsFull);
		stream.Serialize(AITargetingDelay);
		stream.Serialize(PlayerTargetingDelay);
		stream.Serialize(ApproachStopWhenInRange);
		stream.Serialize(IsApproachPursuit);
	}
};
