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

#include "phobosrules.h"
#include "point.h"

class AnimTypeClass;
class CCINIClass;
class CRCEngine;
class SaveStreamClass;
class TechnoClass;
class WarheadTypeClass;
class WeaponTypeClass;


// The ranks CanTargetVeterancy names.
enum RankFlags : unsigned {
	RANK_ROOKIE = 0x1,
	RANK_VETERAN = 0x2,
	RANK_ELITE = 0x4,
	RANK_ALL = 0x7
};


// The ends of a laser LaserPositionUpdate names.
enum LaserFollowFlags : unsigned {
	LASER_FOLLOW_NONE = 0x0,
	LASER_FOLLOW_FIRER = 0x1,
	LASER_FOLLOW_TARGET = 0x2,
	LASER_FOLLOW_ALL = 0x3
};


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
	// TurretRecoil.Suppress: a shot does not push the barrel back.
	bool IsRecoilSuppressed = false;

	// ProjectileRange.ApplyModifiers: what lengthens or shortens the weapon's Range does the same to its ProjectileRange.
	std::optional<bool> ProjectileRangeModified;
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

	// CanTarget.MinHealth and CanTarget.MaxHealth: the health ratio of a target lies above the first and not above the second.
	double TargetMinHealth = 0.0;
	double TargetMaxHealth = 1.0;
	// CanTargetVeterancy: the ranks of a target, as RankFlags.
	unsigned TargetRanks = RANK_ALL;
	// CanTarget.DriverKilled: may vehicles without a driver be targets?
	bool IsTargetingDriverless = true;
	std::optional<bool> IsTargetingCurtained;
	// AutoTarget.IronCurtained: a human player's objects pick targets under the Iron Curtain on their own.
	std::optional<bool> IsAcquiringCurtained;
	// AttackNoThreatBuildings: whether an object picks structures on its own that cannot hurt it.
	std::optional<bool> IsAcquiringHarmless;
	std::optional<bool> IsAttackingFriends;
	std::optional<bool> IsAttackCursorOnFriends;

	// Abductor.ChangeOwner.*: what becomes of an abducted vehicle that had lost its driver.
	bool IsAbductResettingDriver = true;
	bool IsAbductSparingDriverless = false;

	// AmbientDamage.*: what the damage along a beam or wave leaves out, and its own warhead.
	std::optional<bool> IsAmbientSparingTarget;
	WarheadTypeClass * AmbientWarhead = nullptr;

	// Below here is what is shown only.
	// Bolt.Disable1 to Bolt.Disable3: bit n hides strand n of an electric bolt.
	int BoltHiddenStrands = 0;
	// Bolt.Arcs: how often the line of a bolt is split. 0 draws it straight.
	int BoltArcs = 8;
	// Bolt.Duration: the frames a bolt lasts, from 1 to 31.
	int BoltDuration = 17;
	// Bolt.FollowFLH: the bolt's start follows the firer. Not set, it does for a vehicle.
	std::optional<bool> IsBoltFollowing;
	// EBoltZAdjust, LaserZAdjust: added to the depth of the beam's start.
	std::optional<int> BoltZAdjust;
	std::optional<int> LaserZAdjust;
	// EBoltZAdjust.ClampInitialDepthForBuilding: a structure's bolt is never moved backward by the height of its mounting.
	std::optional<bool> IsBoltDepthClamped;
	// LaserPositionUpdate: the ends of a laser that follow their object, as LaserFollowFlags.
	unsigned LaserFollow = LASER_FOLLOW_NONE;
	std::optional<bool> IsLaserStoppedByConversion;
	// VisualScatter: the drawn end of a beam is off the target by a random distance.
	bool IsBeamScattered = false;
	// DiskLaser.Radius: of the ring, in leptons.
	double DiskLaserRadius = 240.0;
	// Anim.Update: the firing animation goes along with the firer's facing.
	std::optional<bool> IsAnimUpdating;
	// IvanBomb.Visibility: the houses, as seen from the planter, that see the bomb, as PhobosRules::AffectedHouse.
	std::optional<unsigned> BombVisibility;

	// Whether the weapon may be fired at the object, given its health, rank and driver.
	bool Allows_Condition(TechnoClass const * target) const;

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

	bool IsTargetingCurtainedForPlayer = true;
	bool IsTargetingCurtainedForAI = false;
	bool IsAcquiringCurtained = true;
	bool IsAmbientSparingTarget = false;
	// Unset, the modifiers count in Phobos rules only.
	std::optional<bool> ProjectileRangeModified;

	int BoltZAdjust = 0;
	int LaserZAdjust = 0;
	bool IsBoltDepthClamped = true;
	bool IsLaserStoppedByConversion = false;
	// VisualScatter.Min and VisualScatter.Max, in leptons.
	int BeamScatterMin = 7;
	int BeamScatterMax = 33;
	bool IsAnimUpdating = false;
	unsigned BombVisibility = PhobosRules::HOUSE_OWNER;

	void Read_General(CCINIClass const & ini, char const * section);
	void Read_Combat(CCINIClass const & ini, char const * section);
	void Read_Audio_Visual(CCINIClass const & ini, char const * section);
	void Serialize(SaveStreamClass & stream);
};
