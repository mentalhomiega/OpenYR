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
#include "weapon.h"


namespace {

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
}


// Only a key that is set takes part, so the rules without them keep the value they had.
void WeaponKeys::Compute_CRC(CRCEngine & crc) const
{
	Add_Range(crc, DelayDuration);
	if (IsDelaySkippedInTransport) crc(IsDelaySkippedInTransport);
	if (IsDelayPausingSequence) crc(IsDelayPausingSequence);
	if (IsDelayOnFirstShotOnly) crc(IsDelayOnFirstShotOnly);
	if (IsBurstInSequence) crc(IsBurstInSequence);
	if (IsBurstAtOnce) crc(IsBurstAtOnce);
	if (FeedbackWeapon != nullptr) crc(FeedbackWeapon->Fetch_ID());
	if (!IsFireOnceResettingSequence) crc(IsFireOnceResettingSequence);
	Add_Range(crc, RearmExtra);
}


void WeaponKeys::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(DelayDuration);
	stream.Serialize(DelayAnim);
	stream.Serialize(DelayOpenToppedAnim);
	stream.Serialize(DelayAnimOffset);
	stream.Serialize(IsDelaySkippedInTransport);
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
}


int WeaponKeys::Pick_Rearm_Extra(void) const
{
	return((RearmExtra ? *RearmExtra : Rule->WeaponDefault.RearmExtra).Pick());
}


void WeaponDefaults::Read_General(CCINIClass const & ini, char const * section)
{
	Read_Range(ini, section, "ROF.RandomDelay", RearmExtra);
}


void WeaponDefaults::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(RearmExtra);
}
