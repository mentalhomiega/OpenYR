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

#include "firingstate.h"

#include "anim.h"
#include "autotest.h"
#include "ftimer.h"
#include "house.h"
#include "phobosrules.h"
#include "savestream.h"
#include "techno.h"
#include "tracker.h"
#include "weapon.h"
#include "weaponkeys.h"

#include <algorithm>


namespace {

// A soldier, or a vehicle that shows its shots with frames of its body. Their firing sequence waits for the shot.
bool Has_Firing_Sequence(TechnoClass const & firer)
{
	return(firer.RTTI == RTTI_INFANTRY || (firer.RTTI == RTTI_UNIT && !firer.Is_Turret_Equipped() && !firer.TClass->IsVoxel));
}


// Whether the weapon waits before the shot the firer is about to take.
bool Has_Delay(TechnoClass const & firer, WeaponTypeClass const & weapon)
{
	WeaponKeys const & keys = weapon.Keys;
	return(keys.DelayDuration
		&& !(firer.Transporter != nullptr && keys.IsDelaySkippedInTransport)
		&& (weapon.Burst <= 1 || !keys.IsDelayOnFirstShotOnly || firer.BurstIndex == 0));
}

}


bool FiringStateClass::Is_Shot_Delayed(TechnoClass & firer, WeaponTypeClass const & weapon, int which)
{
	if (DelayWeapon >= 0 && DelayWeapon != which) {
		Stop_Delay();
	}
	if (!weapon.Keys.DelayDuration) {
		return(false);
	}
	// The firing sequence of these has waited already.
	if (weapon.Keys.IsDelayPausingSequence && Has_Firing_Sequence(firer)) {
		return(false);
	}
	return(Has_Delay(firer, weapon) && Advance_Delay(firer, weapon, which));
}


bool FiringStateClass::Is_Sequence_Delayed(TechnoClass & firer, WeaponTypeClass const & weapon, int which, bool is_firing_frame)
{
	if (DelayWeapon >= 0 && DelayWeapon != which) {
		Stop_Delay();
	}
	if (!weapon.Keys.DelayDuration || !weapon.Keys.IsDelayPausingSequence) {
		return(false);
	}
	if (Has_Delay(firer, weapon)) {
		if (is_firing_frame) {
			IsSequencePaused = true;
		}
		if (Advance_Delay(firer, weapon, which)) {
			return(true);
		}
	}
	IsSequencePaused = false;
	return(false);
}


bool FiringStateClass::Advance_Delay(TechnoClass & firer, WeaponTypeClass const & weapon, int which)
{
	if (!DelayEnd) {
		DelayWeapon = which;
		DelayEnd = Frame + std::max(weapon.Keys.DelayDuration->Pick(), 0);
		AUTOTEST_LOG("delayed fire of %s by %s: frame %d to %d\n", weapon.Name(), firer.TClass->Name(), (int)Frame, *DelayEnd);
		Show_Delay_Anim(firer, weapon, which);
		return(true);
	}
	if (Frame < *DelayEnd) {
		return(true);
	}
	Stop_Delay();
	return(false);
}


void FiringStateClass::Show_Delay_Anim(TechnoClass & firer, WeaponTypeClass const & weapon, int which)
{
	WeaponKeys const & keys = weapon.Keys;
	AnimTypeClass * const type = firer.Transporter != nullptr && keys.DelayOpenToppedAnim != nullptr ? keys.DelayOpenToppedAnim : keys.DelayAnim;
	if (type == nullptr) {
		return;
	}
	Coord const coord = keys.IsDelayAnimCentered ? firer.Center_Coord()
		: firer.FLH_Coord(keys.DelayAnimOffset ? *keys.DelayAnimOffset : firer.Weapon_FLH(which), keys.IsDelayAnimOnTurret);
	AnimClass * const anim = new AnimClass(type, coord);
	anim->OwnerHouse = (HousesType)firer.House->HeapID;
	if (keys.IsDelayAnimAttached) {
		anim->Attach_To(&firer);
		Track_Anim_Holder(&firer);
		HasHeldAnim = true;
		DelayAnim = AnimClass::Held(anim, &firer);
		IsDelayAnimRemoved = keys.IsDelayAnimRemoved;
	}
}


void FiringStateClass::Stop_Delay(void)
{
	DelayEnd.reset();
	DelayWeapon = -1;
	IsSequencePaused = false;
	if (DelayAnim != nullptr && IsDelayAnimRemoved) {
		AnimClass * const anim = DelayAnim;
		DelayAnim = nullptr;
		anim->Delete_Me();
	}
}


int FiringStateClass::Burst_Stage(WeaponTypeClass const & weapon, int burst_index, int & next)
{
	int sum = 0;
	for (int shot = 1; shot <= burst_index + 1; shot++) {
		// Without Burst.Delays the rearm takes 3 to 5 frames. The sequence shows a frame at a time, so two shots are at
		// least one frame apart.
		int const delay = weapon.Burst_Delay(shot);
		if (shot == burst_index + 1) {
			next = sum + (delay < 0 ? 5 : std::max(delay, 1));
			break;
		}
		sum += delay < 0 ? 5 : std::max(delay, 1);
	}
	return(sum);
}


bool FiringStateClass::Is_Delay_Running(void) const
{
	return(DelayEnd && Frame < *DelayEnd);
}


void FiringStateClass::Start_Charge_Turret(WeaponTypeClass const & weapon, int burst_index, int & delay)
{
	ChargeEnd.reset();
	int const shot = weapon.Burst > 1 ? std::max(burst_index - 1, 0) : 0;
	int const frames = PhobosRules::List_Entry(std::span<int const>(weapon.Keys.ChargeTurretDelays), (size_t)shot, 0);
	if (frames > 0) {
		delay = frames;
		ChargeEnd = Frame + frames;
		AUTOTEST_LOG("charge turret of %s runs down in %d frames\n", weapon.Name(), frames);
	}
}


int FiringStateClass::Charge_Turret_Left(int rearm_left)
{
	if (!ChargeEnd) {
		return(rearm_left);
	}
	return(std::max(*ChargeEnd - (int)Frame, 0));
}


void FiringStateClass::Detach(AbstractClass const * target)
{
	if (target == DelayAnim) {
		DelayAnim = nullptr;
	}
}


void FiringStateClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(IsRearmForced);
	stream.Serialize(IsSequenceKept);
	stream.Serialize(DelayEnd);
	stream.Serialize(DelayWeapon);
	stream.Serialize(DelayAnim);
	stream.Serialize(HasHeldAnim);
	stream.Serialize(IsDelayAnimRemoved);
	stream.Serialize(IsSequencePaused);
	stream.Serialize(ChargeEnd);
}
