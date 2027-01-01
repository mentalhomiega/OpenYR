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

class AbstractClass;
class AnimClass;
class SaveStreamClass;
class TechnoClass;
class WeaponTypeClass;


/*
 * What an object is in the middle of while it fires a weapon with the Phobos keys of WeaponKeys.
 */
class FiringStateClass
{
	public:
		// The delay before a shot (DelayedFire.Duration). Starts the delay, or lets it run on, and returns whether the shot waits.
		bool Is_Shot_Delayed(TechnoClass & firer, WeaponTypeClass const & weapon, int which);

		// The same for a soldier or vehicle whose weapon has DelayedFire.PauseFiringSequence, where is_firing_frame is whether
		// the firing sequence has got to its shot. The sequence then stands still while the shot waits.
		bool Is_Sequence_Delayed(TechnoClass & firer, WeaponTypeClass const & weapon, int which, bool is_firing_frame);

		// Ends a delay that is running, for a firer that lost its target or turns to another weapon.
		void Stop_Delay(void);

		// How many frames after its first shot a soldier with Burst.FireWithinSequence fires the shot at burst_index.
		// Also gives the same for the shot after that one.
		static int Burst_Stage(WeaponTypeClass const & weapon, int burst_index, int & next);

		bool Is_Delay_Running(void) const;
		bool Is_Sequence_Paused(void) const {return(IsSequencePaused);}

		// For a firer that left its firing sequence for something else.
		void Resume_Sequence(void) {IsSequencePaused = false;}

		// Starts the count of ChargeTurret.Delays after a shot; burst_index counts the shot itself.
		void Start_Charge_Turret(WeaponTypeClass const & weapon, int burst_index, int & delay);

		// The frames a charge turret still has to run down, given those of the rearm time.
		int Charge_Turret_Left(int rearm_left);

		// Whether an animation of a delay has been stored here. Animations tell such a firer of their end from then on.
		bool Is_Anim_Holder(void) const {return(HasHeldAnim);}

		void Detach(AbstractClass const * target);
		void Serialize(SaveStreamClass & stream);

		// The shot of a burst that no longer fits in the firing sequence: the next rearm is the full one and the burst starts over.
		bool IsRearmForced = false;

		// The soldier keeps its firing sequence when a FireOnce weapon takes its target away.
		bool IsSequenceKept = false;

	private:
		// Starts or checks the delay. Returns whether the shot waits.
		bool Advance_Delay(TechnoClass & firer, WeaponTypeClass const & weapon, int which);
		void Show_Delay_Anim(TechnoClass & firer, WeaponTypeClass const & weapon, int which);

		// The frame the delay is over, while there is one.
		std::optional<int> DelayEnd;
		int DelayWeapon = -1;
		AnimClass * DelayAnim = nullptr;
		bool HasHeldAnim = false;
		bool IsDelayAnimRemoved = false;
		bool IsSequencePaused = false;

		// The frame the turrets have run down under ChargeTurret.Delays.
		std::optional<int> ChargeEnd;
};
