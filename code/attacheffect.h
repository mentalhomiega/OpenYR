/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "phoboseffect.h"

#include <vector>

class AbstractClass;
class AnimClass;
class AnimTypeClass;
class CRCEngine;
class HouseClass;
class SaveStreamClass;
class TechnoClass;
class TechnoTypeClass;
class WarheadTypeClass;


// The Ares AttachEffect.* settings of a warhead or a techno type, read by the type itself.
class AttachEffectTypeClass
{
	public:
		void Serialize(SaveStreamClass & stream);
		void Compute_CRC(CRCEngine & crc) const;

		// A duration of 0, the default, attaches nothing.
		bool Is_Defined(void) const {return(Duration != 0);}

		AnimTypeClass * Animation = nullptr;

		// Frames the effect lasts; -1 lasts until the object leaves the game.
		int Duration = 0;

		bool IsTemporalHidesAnim = false;

		double SpeedMultiplier = 1.0;
		double ArmorMultiplier = 1.0;
		double FirepowerMultiplier = 1.0;
		double ROFMultiplier = 1.0;

		bool IsCloakable = false;
		bool IsForceDecloak = false;
		bool IsDiscardOnEntry = false;
		bool IsPenetratesIronCurtain = false;

		// Techno types only: frames before the effect returns after it ends (negative never), and before it first appears.
		int Delay = 0;
		int InitialDelay = 0;

		// Warheads only: whether every hit adds another instance, and whether a refresh restarts the animation.
		bool IsCumulative = false;
		bool IsAnimResetOnReapply = false;
};


// Creates a looping animation attached to the object as a status effect, owned by house when it is not null.
// Does the cloak of the object leave a status animation of the type on it?
bool Status_Anim_Outlasts_Cloak(TechnoClass const * owner, AnimTypeClass const * type);
AnimClass * Create_Status_Anim(TechnoClass * owner, AnimTypeClass * type, HouseClass const * house);
// Applies what an off-line or warped object does to a status animation (PhobosRules::EffectAnimAction): pauses it,
// draws it as warped, both or neither. Hiding is the caller's to do.
void Apply_Anim_Action(AnimClass * anim, unsigned action);
// Removes a status animation and clears the pointer; a pointer to an animation that no longer exists is only cleared.
void Remove_Status_Anim(AnimClass * & anim);


// The AttachEffect instances on one object, from warheads that hit it and from its own type.
class AttachedEffectsClass
{
	public:
		// The animation belongs to attacker, the house that fired the warhead, when it is known.
		void Attach(TechnoClass * owner, WarheadTypeClass const * warhead, HouseClass const * attacker);
		void AI(TechnoClass * owner);
		void Limbo(TechnoClass * owner);
		void Clear(void);
		void Detach(TechnoClass const * owner, AbstractClass const * target);
		void Serialize(SaveStreamClass & stream);
		void Compute_CRC(CRCEngine & crc) const;

		int Count(void) const {return(int(Effects.size()));}

		// The IDs of the warheads and types the effects come from, with the frames each has left, for a test log.
		std::string Describe(void) const;

		// The products of the multipliers of every attached effect.
		double Speed_Multiplier(void) const;
		double Armor_Multiplier(void) const;
		double Firepower_Multiplier(void) const;
		double ROF_Multiplier(void) const;

		// The armor multiplier for a hit that lands: the product above times that of the Phobos effects whose
		// ArmorMultiplier depends on the warhead, chance, delay or house.
		double Armor_Multiplier(TechnoClass * owner, WarheadTypeClass const * warhead, HouseClass const * attacker);

		bool Is_Cloakable(void) const;

		// The Phobos attached effects (AttachEffectTypes).
		PhobosEffectsClass Phobos;

	private:
		struct EffectStruct
		{
			// The warhead that attached the effect, or null for an effect of the object's own type.
			WarheadTypeClass const * Warhead = nullptr;
			TechnoTypeClass const * Techno = nullptr;

			// Frames left, or -1 for an effect without end.
			int Remaining = 0;

			AnimClass * Anim = nullptr;

			// The house that fired the warhead, or null.
			HouseClass const * Attacker = nullptr;

			AttachEffectTypeClass const & Type(void) const;
			bool Is_Own(TechnoTypeClass const * own) const;
			void Serialize(SaveStreamClass & stream);
		};

		void Update_Anim(TechnoClass * owner, EffectStruct & effect);
		static void Remove_Anim(EffectStruct & effect);
		double Product(double AttachEffectTypeClass::* member) const;

		std::vector<EffectStruct> Effects;

		// Frames until the object's own type attaches its effect again; -1 when it will not.
		int SelfDelay = 0;
		bool IsSelfStarted = false;
};
