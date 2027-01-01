/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#include "always.h"

#include "weaponkeys.h"

#include <algorithm>

#include "_rules.h"
#include "animtype.h"
#include "ccini.h"
#include "ccrand.h"
#include "crc.h"
#include "findmake.h"
#include "optionalkeys.h"
#include "phobostarget.h"
#include "rules.h"
#include "savestream.h"
#include "techno.h"
#include "warhead.h"
#include "weapon.h"


namespace {

constexpr PhobosRules::FlagName LASER_FOLLOW_NAMES[] = {
	{"none", LASER_FOLLOW_NONE}, {"firer", LASER_FOLLOW_FIRER}, {"target", LASER_FOLLOW_TARGET}, {"all", LASER_FOLLOW_ALL}
};


// "frames" or "least,most".
void Read_Range(CCINIClass const & ini, char const * section, char const * entry, FrameRange & range)
{
	std::vector<int> const numbers = Get_Int_Vector(ini, section, entry, {});
	if (!numbers.empty()) {
		range.Low = numbers[0];
		range.High = numbers.size() > 1 ? numbers[1] : numbers[0];
	}
}


void Read_Range(CCINIClass const & ini, char const * section, char const * entry, std::optional<FrameRange> & range)
{
	if (ini.Is_Present(section, entry)) {
		FrameRange value = range.value_or(FrameRange());
		Read_Range(ini, section, entry, value);
		range = value;
	}
}


// A distance in cells, as leptons.
int Get_Cells(CCINIClass const & ini, char const * section, char const * entry, int fallback)
{
	return(ini.Is_Present(section, entry) ? (int)(ini.Get_Float(section, entry, 0.0) * CELL_LEPTON_W) : fallback);
}


void Read_Cells(CCINIClass const & ini, char const * section, char const * entry, std::optional<int> & value)
{
	if (ini.Is_Present(section, entry)) {
		value = Get_Cells(ini, section, entry, 0);
	}
}


void Add_Range(CRCEngine & crc, std::optional<FrameRange> const & range)
{
	if (range) {
		crc(range->Low);
		crc(range->High);
	}
}

}


int FrameRange::Pick(void) const
{
	return(Low < High ? Random_Pick(Low, High) : Low);
}


void FrameRange::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Low);
	stream.Serialize(High);
}


void WeaponKeys::Read_INI(CCINIClass const & ini, char const * section)
{
	Read_Range(ini, section, "DelayedFire.Duration", DelayDuration);
	IsDelaySkippedInTransport = ini.Get_Bool(section, "DelayedFire.SkipInTransport", IsDelaySkippedInTransport);
	IsRecoilSuppressed = ini.Get_Bool(section, "TurretRecoil.Suppress", IsRecoilSuppressed);
	OptionalKeys::Read(ini, section, "ProjectileRange.ApplyModifiers", ProjectileRangeModified);
	DelayAnim = TGet_Class(ini, section, "DelayedFire.Animation", DelayAnim);
	DelayOpenToppedAnim = TGet_Class(ini, section, "DelayedFire.OpenToppedAnimation", DelayOpenToppedAnim);
	IsDelayAnimAttached = ini.Get_Bool(section, "DelayedFire.AnimIsAttached", IsDelayAnimAttached);
	std::vector<int> const offset = Get_Int_Vector(ini, section, "DelayedFire.AnimOffset", {});
	if (offset.size() >= 3) {
		DelayAnimOffset = TPoint3D<int>(offset[0], offset[1], offset[2]);
	}
	IsDelayAnimOnTurret = ini.Get_Bool(section, "DelayedFire.AnimOnTurret", IsDelayAnimOnTurret);
	IsDelayAnimCentered = ini.Get_Bool(section, "DelayedFire.CenterAnimOnFirer", IsDelayAnimCentered);
	IsDelayAnimRemoved = ini.Get_Bool(section, "DelayedFire.RemoveAnimOnNoDelay", IsDelayAnimRemoved);
	IsDelayPausingSequence = ini.Get_Bool(section, "DelayedFire.PauseFiringSequence", IsDelayPausingSequence);
	IsDelayOnFirstShotOnly = ini.Get_Bool(section, "DelayedFire.OnlyOnInitialBurst", IsDelayOnFirstShotOnly);

	IsBurstInSequence = ini.Get_Bool(section, "Burst.FireWithinSequence", IsBurstInSequence);
	IsBurstAtOnce = ini.Get_Bool(section, "Burst.NoDelay", IsBurstAtOnce);
	FeedbackWeapon = TGet_Class(ini, section, "FeedbackWeapon", FeedbackWeapon);
	IsFireOnceResettingSequence = ini.Get_Bool(section, "FireOnce.ResetSequence", IsFireOnceResettingSequence);
	ChargeTurretDelays = Get_Int_Vector(ini, section, "ChargeTurret.Delays", ChargeTurretDelays);
	Read_Range(ini, section, "ROF.RandomDelay", RearmExtra);

	Read_Cells(ini, section, "ExtraRange.TargetMoving", TargetMovingRange);
	Read_Cells(ini, section, "ExtraRange.FirerMoving", FirerMovingRange);
	Read_Cells(ini, section, "ExtraRange.Prefiring", PrefiringRange);
	OptionalKeys::Read(ini, section, "ExtraRange.Prefiring.IncludeBurst", IsPrefiringInBurst);
	OptionalKeys::Read(ini, section, "KeepRange.AllowAI", IsKeepRangeForAI);
	OptionalKeys::Read(ini, section, "KeepRange.AllowPlayer", IsKeepRangeForPlayer);
	OptionalKeys::Read(ini, section, "KeepRange.EarlyStopFrame", KeepRangeEarlyStop);
	OptionalKeys::Read(ini, section, "CylinderRangefinding", IsCylinderRange);
	OptionalKeys::Read(ini, section, "OmniFire.TurnToTarget", IsOmniFireTurning);
	OptionalKeys::Read(ini, section, "Strafing", IsStrafing);
	OptionalKeys::Read(ini, section, "Strafing.SimulateBurst", IsStrafeAlternating);
	OptionalKeys::Read(ini, section, "Strafing.UseAmmoPerShot", IsStrafeAmmoPerShot);
	OptionalKeys::Read(ini, section, "Strafing.TargetCell", IsStrafeOnCell);
	OptionalKeys::Read(ini, section, "Strafing.EndDelay", StrafeEndDelay);
	OptionalKeys::Read(ini, section, "KickOutPassengers", IsDroppingPassengers);
	KeepRange = Get_Cells(ini, section, "KeepRange", KeepRange);

	TargetMinHealth = ini.Get_Float(section, "CanTarget.MinHealth", TargetMinHealth);
	TargetMaxHealth = ini.Get_Float(section, "CanTarget.MaxHealth", TargetMaxHealth);
	IsTargetingDriverless = ini.Get_Bool(section, "CanTarget.DriverKilled", IsTargetingDriverless);
	TargetRanks = Get_Phobos_Flags(ini, section, "CanTargetVeterancy", TargetRanks, PhobosRules::RANK_NAMES);
	OptionalKeys::Read(ini, section, "CanTarget.IronCurtained", IsTargetingCurtained);
	OptionalKeys::Read(ini, section, "AutoTarget.IronCurtained", IsAcquiringCurtained);
	OptionalKeys::Read(ini, section, "AttackNoThreatBuildings", IsAcquiringHarmless);
	OptionalKeys::Read(ini, section, "AttackFriendlies", IsAttackingFriends);
	OptionalKeys::Read(ini, section, "AttackCursorOnFriendlies", IsAttackCursorOnFriends);
	IsAbductResettingDriver = ini.Get_Bool(section, "Abductor.ChangeOwner.ResetDriverKilled", IsAbductResettingDriver);
	IsAbductSparingDriverless = ini.Get_Bool(section, "Abductor.ChangeOwner.IgnoreDriverKilled", IsAbductSparingDriverless);
	OptionalKeys::Read(ini, section, "AmbientDamage.IgnoreTarget", IsAmbientSparingTarget);
	AmbientWarhead = TGet_Class(ini, section, "AmbientDamage.Warhead", AmbientWarhead);

	static char const * const STRAND_KEYS[] = {"Bolt.Disable1", "Bolt.Disable2", "Bolt.Disable3"};
	for (int strand = 0; strand < 3; strand++) {
		int const bit = 1 << strand;
		BoltHiddenStrands = ini.Get_Bool(section, STRAND_KEYS[strand], (BoltHiddenStrands & bit) != 0) ? BoltHiddenStrands | bit : BoltHiddenStrands & ~bit;
	}
	BoltArcs = ini.Get_Int(section, "Bolt.Arcs", BoltArcs);
	BoltDuration = std::clamp(ini.Get_Int(section, "Bolt.Duration", BoltDuration), 1, 31);
	OptionalKeys::Read(ini, section, "Bolt.FollowFLH", IsBoltFollowing);
	OptionalKeys::Read(ini, section, "EBoltZAdjust", BoltZAdjust);
	OptionalKeys::Read(ini, section, "EBoltZAdjust.ClampInitialDepthForBuilding", IsBoltDepthClamped);
	OptionalKeys::Read(ini, section, "LaserZAdjust", LaserZAdjust);
	LaserFollow = Get_Phobos_Choice(ini, section, "LaserPositionUpdate", LaserFollow, LASER_FOLLOW_NAMES);
	OptionalKeys::Read(ini, section, "LaserPositionUpdate.StopOnFirerConvert", IsLaserStoppedByConversion);
	IsBeamScattered = ini.Get_Bool(section, "VisualScatter", IsBeamScattered);
	DiskLaserRadius = ini.Get_Float(section, "DiskLaser.Radius", DiskLaserRadius);
	OptionalKeys::Read(ini, section, "Anim.Update", IsAnimUpdating);
	if (ini.Is_Present(section, "IvanBomb.Visibility")) {
		BombVisibility = Get_Phobos_Flags(ini, section, "IvanBomb.Visibility", BombVisibility.value_or(PhobosRules::HOUSE_OWNER), PhobosRules::HOUSE_NAMES);
	}
}


// Only a key that is set takes part, so the rules without them keep the value they had.
void WeaponKeys::Compute_CRC(CRCEngine & crc) const
{
	Add_Range(crc, DelayDuration);
	if (IsDelaySkippedInTransport) crc(IsDelaySkippedInTransport);
	if (IsRecoilSuppressed) crc(IsRecoilSuppressed);
	OptionalKeys::Add(crc, ProjectileRangeModified);
	if (IsDelayPausingSequence) crc(IsDelayPausingSequence);
	if (IsDelayOnFirstShotOnly) crc(IsDelayOnFirstShotOnly);
	if (IsBurstInSequence) crc(IsBurstInSequence);
	if (IsBurstAtOnce) crc(IsBurstAtOnce);
	if (FeedbackWeapon != nullptr) crc(FeedbackWeapon->Fetch_ID());
	if (!IsFireOnceResettingSequence) crc(IsFireOnceResettingSequence);
	Add_Range(crc, RearmExtra);
	OptionalKeys::Add(crc, TargetMovingRange);
	OptionalKeys::Add(crc, FirerMovingRange);
	OptionalKeys::Add(crc, PrefiringRange);
	OptionalKeys::Add(crc, IsPrefiringInBurst);
	OptionalKeys::Add(crc, IsKeepRangeForAI);
	OptionalKeys::Add(crc, IsKeepRangeForPlayer);
	OptionalKeys::Add(crc, KeepRangeEarlyStop);
	OptionalKeys::Add(crc, IsCylinderRange);
	OptionalKeys::Add(crc, IsOmniFireTurning);
	OptionalKeys::Add(crc, IsStrafing);
	OptionalKeys::Add(crc, IsStrafeAlternating);
	OptionalKeys::Add(crc, IsStrafeAmmoPerShot);
	OptionalKeys::Add(crc, IsStrafeOnCell);
	OptionalKeys::Add(crc, StrafeEndDelay);
	OptionalKeys::Add(crc, IsDroppingPassengers);
	if (KeepRange != 0) crc(KeepRange);
	if (TargetMinHealth != 0.0) crc(TargetMinHealth);
	if (TargetMaxHealth != 1.0) crc(TargetMaxHealth);
	if (TargetRanks != RANK_ALL) crc((int)TargetRanks);
	if (!IsTargetingDriverless) crc(IsTargetingDriverless);
	OptionalKeys::Add(crc, IsTargetingCurtained);
	OptionalKeys::Add(crc, IsAcquiringCurtained);
	OptionalKeys::Add(crc, IsAcquiringHarmless);
	OptionalKeys::Add(crc, IsAttackingFriends);
	OptionalKeys::Add(crc, IsAttackCursorOnFriends);
	if (!IsAbductResettingDriver) crc(IsAbductResettingDriver);
	if (IsAbductSparingDriverless) crc(IsAbductSparingDriverless);
	OptionalKeys::Add(crc, IsAmbientSparingTarget);
	if (AmbientWarhead != nullptr) crc(AmbientWarhead->Fetch_ID());
	// A scattered beam draws from the game's random numbers.
	if (IsBeamScattered) crc(IsBeamScattered);
	OptionalKeys::Add(crc, IsAnimUpdating);
}


bool WeaponKeys::Allows_Condition(TechnoClass const * target) const
{
	if (target == nullptr) {
		return(true);
	}
	if (TargetMinHealth > 0.0 || TargetMaxHealth < 1.0) {
		double const health = target->HealthRatio;
		if (health > TargetMaxHealth || (health > 0.0 ? health <= TargetMinHealth : health < TargetMinHealth)) {
			return(false);
		}
	}
	if (TargetRanks != RANK_ALL) {
		unsigned const rank = target->Veterancy.Is_Elite() ? RANK_ELITE : target->Veterancy.Is_Veteran() ? RANK_VETERAN : RANK_ROOKIE;
		if ((TargetRanks & rank) == 0) {
			return(false);
		}
	}
	return(IsTargetingDriverless || !target->IsDriverKilled);
}


void WeaponKeys::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(DelayDuration);
	stream.Serialize(DelayAnim);
	stream.Serialize(DelayOpenToppedAnim);
	stream.Serialize(DelayAnimOffset);
	stream.Serialize(IsDelaySkippedInTransport);
	stream.Serialize(IsRecoilSuppressed);
	stream.Serialize(ProjectileRangeModified);
	stream.Serialize(IsDelayAnimAttached);
	stream.Serialize(IsDelayAnimOnTurret);
	stream.Serialize(IsDelayAnimCentered);
	stream.Serialize(IsDelayAnimRemoved);
	stream.Serialize(IsDelayPausingSequence);
	stream.Serialize(IsDelayOnFirstShotOnly);
	stream.Serialize(IsBurstInSequence);
	stream.Serialize(IsBurstAtOnce);
	stream.Serialize(FeedbackWeapon);
	stream.Serialize(IsFireOnceResettingSequence);
	stream.Serialize(ChargeTurretDelays);
	stream.Serialize(RearmExtra);
	stream.Serialize(TargetMovingRange);
	stream.Serialize(FirerMovingRange);
	stream.Serialize(PrefiringRange);
	stream.Serialize(IsPrefiringInBurst);
	stream.Serialize(IsKeepRangeForAI);
	stream.Serialize(IsKeepRangeForPlayer);
	stream.Serialize(KeepRangeEarlyStop);
	stream.Serialize(IsCylinderRange);
	stream.Serialize(IsOmniFireTurning);
	stream.Serialize(IsStrafing);
	stream.Serialize(IsStrafeAlternating);
	stream.Serialize(IsStrafeAmmoPerShot);
	stream.Serialize(IsStrafeOnCell);
	stream.Serialize(StrafeEndDelay);
	stream.Serialize(IsDroppingPassengers);
	stream.Serialize(KeepRange);
	stream.Serialize(TargetMinHealth);
	stream.Serialize(TargetMaxHealth);
	stream.Serialize(TargetRanks);
	stream.Serialize(IsTargetingDriverless);
	stream.Serialize(IsTargetingCurtained);
	stream.Serialize(IsAcquiringCurtained);
	stream.Serialize(IsAcquiringHarmless);
	stream.Serialize(IsAttackingFriends);
	stream.Serialize(IsAttackCursorOnFriends);
	stream.Serialize(IsAbductResettingDriver);
	stream.Serialize(IsAbductSparingDriverless);
	stream.Serialize(IsAmbientSparingTarget);
	stream.Serialize(AmbientWarhead);
	stream.Serialize(BoltHiddenStrands);
	stream.Serialize(BoltArcs);
	stream.Serialize(BoltDuration);
	stream.Serialize(IsBoltFollowing);
	stream.Serialize(BoltZAdjust);
	stream.Serialize(LaserZAdjust);
	stream.Serialize(IsBoltDepthClamped);
	stream.Serialize(LaserFollow);
	stream.Serialize(IsLaserStoppedByConversion);
	stream.Serialize(IsBeamScattered);
	stream.Serialize(DiskLaserRadius);
	stream.Serialize(IsAnimUpdating);
	stream.Serialize(BombVisibility);
}


int WeaponKeys::Pick_Rearm_Extra(void) const
{
	return((RearmExtra ? *RearmExtra : Rule->WeaponDefault.RearmExtra).Pick());
}


void WeaponDefaults::Read_General(CCINIClass const & ini, char const * section)
{
	Read_Range(ini, section, "ROF.RandomDelay", RearmExtra);
	TargetMovingRange = Get_Cells(ini, section, "ExtraRange.TargetMoving", TargetMovingRange);
	IsTargetMovingRangeForCloseOnly = ini.Get_Bool(section, "ExtraRange.TargetMoving.CloseRangeOnly", IsTargetMovingRangeForCloseOnly);
	FirerMovingRange = Get_Cells(ini, section, "ExtraRange.FirerMoving", FirerMovingRange);
	PrefiringRange = Get_Cells(ini, section, "ExtraRange.Prefiring", PrefiringRange);
	IsPrefiringInBurst = ini.Get_Bool(section, "ExtraRange.Prefiring.IncludeBurst", IsPrefiringInBurst);
	IsKeepRangeForAI = ini.Get_Bool(section, "KeepRange.AllowAI", IsKeepRangeForAI);
	IsKeepRangeForPlayer = ini.Get_Bool(section, "KeepRange.AllowPlayer", IsKeepRangeForPlayer);
	KeepRangeEarlyStop = ini.Get_Int(section, "KeepRange.EarlyStopFrame", KeepRangeEarlyStop);
	IsCylinderRange = ini.Get_Bool(section, "CylinderRangefinding", IsCylinderRange);
	IsOmniFireTurning = ini.Get_Bool(section, "OmniFire.TurnToTarget", IsOmniFireTurning);
	IsStrafeAlternating = ini.Get_Bool(section, "Strafing.SimulateBurst", IsStrafeAlternating);
	IsStrafeAmmoPerShot = ini.Get_Bool(section, "Strafing.UseAmmoPerShot", IsStrafeAmmoPerShot);
	IsStrafeOnCell = ini.Get_Bool(section, "Strafing.TargetCell", IsStrafeOnCell);
	IsDroppingPassengers = ini.Get_Bool(section, "AircraftWeapon.KickOutPassengers", IsDroppingPassengers);
	IsAmbientSparingTarget = ini.Get_Bool(section, "AmbientDamage.IgnoreTarget", IsAmbientSparingTarget);
}


void WeaponDefaults::Read_Combat(CCINIClass const & ini, char const * section)
{
	IsTargetingCurtainedForPlayer = ini.Get_Bool(section, "CanTarget.IronCurtained", IsTargetingCurtainedForPlayer);
	IsTargetingCurtainedForAI = ini.Get_Bool(section, "CanTargetAI.IronCurtained", IsTargetingCurtainedForAI);
	IsAcquiringCurtained = ini.Get_Bool(section, "AutoTarget.IronCurtained", IsAcquiringCurtained);
	OptionalKeys::Read(ini, section, "ProjectileRange.ApplyModifiers", ProjectileRangeModified);
}


void WeaponDefaults::Read_Audio_Visual(CCINIClass const & ini, char const * section)
{
	BoltZAdjust = ini.Get_Int(section, "EBoltZAdjust", BoltZAdjust);
	LaserZAdjust = ini.Get_Int(section, "LaserZAdjust", LaserZAdjust);
	IsBoltDepthClamped = ini.Get_Bool(section, "EBoltZAdjust.ClampInitialDepthForBuilding", IsBoltDepthClamped);
	IsLaserStoppedByConversion = ini.Get_Bool(section, "LaserPositionUpdate.StopOnFirerConvert", IsLaserStoppedByConversion);
	BeamScatterMin = Get_Cells(ini, section, "VisualScatter.Min", BeamScatterMin);
	BeamScatterMax = Get_Cells(ini, section, "VisualScatter.Max", BeamScatterMax);
	IsAnimUpdating = ini.Get_Bool(section, "FiringAnim.Update", IsAnimUpdating);
	BombVisibility = Get_Phobos_Flags(ini, section, "IvanIconVisibility", BombVisibility, PhobosRules::HOUSE_NAMES);
}


void WeaponDefaults::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(RearmExtra);
	stream.Serialize(ProjectileRangeModified);
	stream.Serialize(TargetMovingRange);
	stream.Serialize(IsTargetMovingRangeForCloseOnly);
	stream.Serialize(FirerMovingRange);
	stream.Serialize(PrefiringRange);
	stream.Serialize(IsPrefiringInBurst);
	stream.Serialize(IsKeepRangeForAI);
	stream.Serialize(IsKeepRangeForPlayer);
	stream.Serialize(KeepRangeEarlyStop);
	stream.Serialize(IsCylinderRange);
	stream.Serialize(IsOmniFireTurning);
	stream.Serialize(IsStrafeAlternating);
	stream.Serialize(IsStrafeAmmoPerShot);
	stream.Serialize(IsStrafeOnCell);
	stream.Serialize(IsDroppingPassengers);
	stream.Serialize(IsTargetingCurtainedForPlayer);
	stream.Serialize(IsTargetingCurtainedForAI);
	stream.Serialize(IsAcquiringCurtained);
	stream.Serialize(IsAmbientSparingTarget);
	stream.Serialize(BoltZAdjust);
	stream.Serialize(LaserZAdjust);
	stream.Serialize(IsBoltDepthClamped);
	stream.Serialize(IsLaserStoppedByConversion);
	stream.Serialize(BeamScatterMin);
	stream.Serialize(BeamScatterMax);
	stream.Serialize(IsAnimUpdating);
	stream.Serialize(BombVisibility);
}
