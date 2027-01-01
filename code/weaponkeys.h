/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#pragma once

#include <optional>
#include <vector>

#include "point.h"

class AnimTypeClass;
class CCINIClass;
class CRCEngine;
class SaveStreamClass;
class WeaponTypeClass;


// A number of frames, or a range of them to draw from.
struct FrameRange
{
	int Low = 0;
	int High = 0;

	int Pick(void) const;
	void Serialize(SaveStreamClass & stream);
};


/*
 * Keys Phobos adds to a weapon. One that is not set takes its value from WeaponDefaults.
 */
struct WeaponKeys
{
	// DelayedFire.Duration: the frames between the order to fire and the shot.
	std::optional<FrameRange> DelayDuration;
	AnimTypeClass * DelayAnim = nullptr;
	// DelayedFire.OpenToppedAnimation: shown in place of DelayAnim while the firer is in a transport.
	AnimTypeClass * DelayOpenToppedAnim = nullptr;
	std::optional<TPoint3D<int>> DelayAnimOffset;
	bool IsDelaySkippedInTransport = false;
	bool IsDelayAnimAttached = true;
	bool IsDelayAnimOnTurret = true;
	bool IsDelayAnimCentered = false;
	bool IsDelayAnimRemoved = false;
	// DelayedFire.PauseFiringSequence: a soldier holds the frame that fires until the delay is over.
	bool IsDelayPausingSequence = false;
	bool IsDelayOnFirstShotOnly = false;

	// Burst.FireWithinSequence: a soldier fires its burst in one run of the firing sequence, paced by Burst.Delays.
	bool IsBurstInSequence = false;
	// Burst.NoDelay: a soldier or vehicle fires the whole burst in one frame.
	bool IsBurstAtOnce = false;

	// FeedbackWeapon: goes off at the firer with each shot.
	WeaponTypeClass * FeedbackWeapon = nullptr;
	// FireOnce.ResetSequence=no: a soldier plays its firing sequence to the end after a FireOnce shot.
	bool IsFireOnceResettingSequence = true;
	// ChargeTurret.Delays: how long the turrets of a ChargeTurret run down after each shot of a burst.
	std::vector<int> ChargeTurretDelays;
	// ROF.RandomDelay: added to the rearm time.
	std::optional<FrameRange> RearmExtra;

	// ExtraRange.*: leptons added to the range while the target moves, the firer moves, or the firer has begun to fire.
	std::optional<int> TargetMovingRange;
	std::optional<int> FirerMovingRange;
	std::optional<int> PrefiringRange;
	std::optional<bool> IsPrefiringInBurst;
	// KeepRange: the distance in leptons kept from the target while reloading. At least this far if positive, at most if negative.
	int KeepRange = 0;
	std::optional<bool> IsKeepRangeForAI;
	std::optional<bool> IsKeepRangeForPlayer;
	std::optional<int> KeepRangeEarlyStop;
	// CylinderRangefinding: the range is measured without the height.
	std::optional<bool> IsCylinderRange;
	// OmniFire.TurnToTarget: a vehicle turns to its target although an OmniFire weapon does not need it.
	std::optional<bool> IsOmniFireTurning;

	// Strafing: whether aircraft attack with the weapon in strafing runs. Not set, the projectile decides.
	std::optional<bool> IsStrafing;
	// Strafing.SimulateBurst: the shots of a run leave the two sides in turn.
	std::optional<bool> IsStrafeAlternating;
	// Strafing.UseAmmoPerShot: each shot of a run takes one point of ammo.
	std::optional<bool> IsStrafeAmmoPerShot;
	// Strafing.TargetCell: after the first shot the run goes on against the target's cell.
	std::optional<bool> IsStrafeOnCell;
	// Strafing.EndDelay: the frames after the last shot of a run.
	std::optional<int> StrafeEndDelay;
	// KickOutPassengers: an aircraft drops its passengers in place of firing.
	std::optional<bool> IsDroppingPassengers;

	void Read_INI(CCINIClass const & ini, char const * section);
	void Compute_CRC(CRCEngine & crc) const;
	void Serialize(SaveStreamClass & stream);

	// Whether the whole burst is fired in one frame. A delay before every shot rules that out.
	bool Is_Burst_At_Once(int burst) const
	{
		return(IsBurstAtOnce && burst > 1 && (!DelayDuration || IsDelayOnFirstShotOnly));
	}

	// The frames to add to a rearm time.
	int Pick_Rearm_Extra(void) const;
};


/*
 * What the weapon keys above are for a weapon that does not set them.
 */
struct WeaponDefaults
{
	FrameRange RearmExtra = {0, 2};

	int TargetMovingRange = 0;
	bool IsTargetMovingRangeForCloseOnly = false;
	int FirerMovingRange = 0;
	int PrefiringRange = 0;
	bool IsPrefiringInBurst = true;
	bool IsKeepRangeForAI = false;
	bool IsKeepRangeForPlayer = false;
	int KeepRangeEarlyStop = 0;
	bool IsCylinderRange = false;
	bool IsOmniFireTurning = false;

	bool IsStrafeAlternating = false;
	bool IsStrafeAmmoPerShot = false;
	bool IsStrafeOnCell = false;
	bool IsDroppingPassengers = true;

	void Read_General(CCINIClass const & ini, char const * section);
	void Serialize(SaveStreamClass & stream);
};
