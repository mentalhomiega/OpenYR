/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "attacheffect.h"

#include "anim.h"
#include "animtype.h"
#include "computerai.h"
#include "crc.h"
#include "dbgprint.h"
#include "globals.h"
#include "house.h"
#include "savestream.h"
#include "techno.h"
#include "techtype.h"
#include "tracker.h"
#include "warhead.h"

#include <algorithm>
#include <climits>


void AttachEffectTypeClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Animation);
	stream.Serialize(Duration);
	stream.Serialize(IsTemporalHidesAnim);
	stream.Serialize(SpeedMultiplier);
	stream.Serialize(ArmorMultiplier);
	stream.Serialize(FirepowerMultiplier);
	stream.Serialize(ROFMultiplier);
	stream.Serialize(IsCloakable);
	stream.Serialize(IsForceDecloak);
	stream.Serialize(IsDiscardOnEntry);
	stream.Serialize(IsPenetratesIronCurtain);
	stream.Serialize(Delay);
	stream.Serialize(InitialDelay);
	stream.Serialize(IsCumulative);
	stream.Serialize(IsAnimResetOnReapply);
}


void AttachEffectTypeClass::Compute_CRC(CRCEngine & crc) const
{
	crc(Duration);
	crc(SpeedMultiplier);
	crc(ArmorMultiplier);
	crc(FirepowerMultiplier);
	crc(ROFMultiplier);
	crc(IsCloakable);
	crc(IsForceDecloak);
	crc(IsDiscardOnEntry);
	crc(IsPenetratesIronCurtain);
	crc(Delay);
	crc(InitialDelay);
	crc(IsCumulative);
}


AttachEffectTypeClass const & AttachedEffectsClass::EffectStruct::Type(void) const
{
	return(Warhead != nullptr ? Warhead->AttachEffect : Techno->AttachEffect);
}


bool AttachedEffectsClass::EffectStruct::Is_Own(TechnoTypeClass const * own) const
{
	return(Warhead == nullptr && Techno == own);
}


void AttachedEffectsClass::EffectStruct::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Warhead);
	stream.Serialize(Techno);
	stream.Serialize(Remaining);
	stream.Serialize(Anim);
	if (stream.Revision() >= COMPUTER_AI_REVISION) {
		stream.Serialize(Attacker);
	}
}


namespace {

void Force_Decloak(TechnoClass * owner, AttachEffectTypeClass const & type)
{
	if (type.IsForceDecloak && owner->Cloak != UNCLOAKED) {
		owner->Do_Uncloak();
	}
}


int Self_Delay(TechnoTypeClass const * type)
{
	return(type->AttachEffect.Delay < 0 ? -1 : type->AttachEffect.Delay);
}

}


/// <summary>
/// Attaches the warhead's effect to the object, or restarts the duration of the one it already
/// has from that warhead unless the warhead is AttachEffect.Cumulative (Ares). The animation
/// belongs to the attacker's house, which its damage then spares or helps.
/// </summary>
void AttachedEffectsClass::Attach(TechnoClass * owner, WarheadTypeClass const * warhead, HouseClass const * attacker)
{
	AttachEffectTypeClass const & type = warhead->AttachEffect;
	if (!type.Is_Defined()) {
		return;
	}

	EffectStruct * effect = nullptr;
	if (!type.IsCumulative) {
		for (EffectStruct & existing : Effects) {
			if (existing.Warhead == warhead) {
				effect = &existing;
				break;
			}
		}
	}

	if (effect != nullptr) {
		effect->Attacker = attacker;
		effect->Remaining = type.Duration;
		if (type.IsAnimResetOnReapply) {
			Remove_Anim(*effect);
		}
	} else {
		EffectStruct added;
		added.Warhead = warhead;
		added.Attacker = attacker;
		added.Remaining = type.Duration;
		Effects.push_back(added);
		effect = &Effects.back();
	}

	Force_Decloak(owner, type);
	Update_Anim(owner, *effect);
}


/// <summary>
/// Counts down every effect, ends those that ran out, and attaches the effect of the object's own
/// type when its delay has passed. Nothing counts down while the object is off the map or being
/// warped out by a temporal weapon.
/// </summary>
void AttachedEffectsClass::AI(TechnoClass * owner)
{
	if (owner->Strength <= 0) {
		Clear();
		return;
	}
	Phobos.AI(owner);
	if (owner->IsInLimbo || owner->IsBeingWarpedOut) {
		for (EffectStruct & effect : Effects) {
			Update_Anim(owner, effect);
		}
		return;
	}

	TechnoTypeClass const * own = owner->TClass;
	for (size_t index = 0; index < Effects.size();) {
		EffectStruct & effect = Effects[index];
		if (effect.Remaining > 0 && --effect.Remaining == 0) {
			if (effect.Is_Own(own)) {
				SelfDelay = Self_Delay(own);
			}
			Remove_Anim(effect);
			Effects.erase(Effects.begin() + index);
			continue;
		}
		Update_Anim(owner, effect);
		index++;
	}

	AttachEffectTypeClass const & type = own->AttachEffect;
	if (type.Is_Defined()) {
		if (!IsSelfStarted) {
			IsSelfStarted = true;
			SelfDelay = std::max(type.InitialDelay, 0);
		}
		bool const active = std::any_of(Effects.begin(), Effects.end(), [own](EffectStruct const & effect) {
			return(effect.Is_Own(own));
		});
		if (!active && SelfDelay >= 0) {
			if (SelfDelay > 0) {
				SelfDelay--;
			} else if (!owner->Is_Iron_Curtained() || type.IsPenetratesIronCurtain) {
				EffectStruct added;
				added.Techno = own;
				added.Remaining = type.Duration;
				Effects.push_back(added);
				Force_Decloak(owner, type);
				Update_Anim(owner, Effects.back());
			}
		}
	}
}


/*
 * Removes the animations of an object leaving the map, and the effects that end on entry. A
 * discarded effect of the object's own type starts its AttachEffect.Delay as if it had run out.
 */
void AttachedEffectsClass::Limbo(TechnoClass * owner)
{
	for (EffectStruct & effect : Effects) {
		Remove_Anim(effect);
		if (effect.Is_Own(owner->TClass) && effect.Type().IsDiscardOnEntry) {
			SelfDelay = Self_Delay(effect.Techno);
		}
	}
	std::erase_if(Effects, [](EffectStruct const & effect) { return(effect.Type().IsDiscardOnEntry); });
	Phobos.Limbo(owner);
}


void AttachedEffectsClass::Clear(void)
{
	for (EffectStruct & effect : Effects) {
		Remove_Anim(effect);
	}
	Effects.clear();
	Phobos.Clear();
}


void AttachedEffectsClass::Detach(TechnoClass const * owner, AbstractClass const * target)
{
	for (EffectStruct & effect : Effects) {
		if (effect.Anim == target) {
			effect.Anim = nullptr;
		}
	}
	Phobos.Detach(owner, target);
}


void AttachedEffectsClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Effects);
	stream.Serialize(SelfDelay);
	stream.Serialize(IsSelfStarted);
	stream.Serialize(Phobos);
}


void AttachedEffectsClass::Compute_CRC(CRCEngine & crc) const
{
	crc(int(Effects.size()));
	for (EffectStruct const & effect : Effects) {
		crc(effect.Remaining);
		crc(effect.Warhead != nullptr);
	}
	crc(SelfDelay);
	crc(IsSelfStarted);
	if (!Phobos.Is_Empty()) {
		Phobos.Compute_CRC(crc);
	}
}


std::string AttachedEffectsClass::Describe(void) const
{
	std::string text;
	for (EffectStruct const & effect : Effects) {
		char const * name = effect.Warhead != nullptr ? effect.Warhead->Name() : (effect.Techno != nullptr ? effect.Techno->Name() : "?");
		text += std::string(text.empty() ? "" : ",") + name + ":" + std::to_string(effect.Remaining);
	}
	return(text);
}


double AttachedEffectsClass::Product(double AttachEffectTypeClass::* member) const
{
	double value = 1.0;
	for (EffectStruct const & effect : Effects) {
		value *= effect.Type().*member;
	}
	return(value);
}


double AttachedEffectsClass::Speed_Multiplier(void) const
{
	return(Product(&AttachEffectTypeClass::SpeedMultiplier) * Phobos.Product(&EffectTypeClass::SpeedMultiplier));
}


double AttachedEffectsClass::Armor_Multiplier(void) const
{
	return(Product(&AttachEffectTypeClass::ArmorMultiplier) * Phobos.Product(&EffectTypeClass::ArmorMultiplier));
}


double AttachedEffectsClass::Armor_Multiplier(TechnoClass * owner, WarheadTypeClass const * warhead, HouseClass const * attacker)
{
	double const multiplier = Armor_Multiplier();
	return(Phobos.Is_Empty() ? multiplier : multiplier * Phobos.Hit_Armor_Multiplier(owner, warhead, attacker));
}


double AttachedEffectsClass::Firepower_Multiplier(void) const
{
	return(Product(&AttachEffectTypeClass::FirepowerMultiplier) * Phobos.Product(&EffectTypeClass::FirepowerMultiplier));
}


double AttachedEffectsClass::ROF_Multiplier(void) const
{
	return(Product(&AttachEffectTypeClass::ROFMultiplier) * Phobos.Product(&EffectTypeClass::ROFMultiplier));
}


bool AttachedEffectsClass::Is_Cloakable(void) const
{
	return(std::any_of(Effects.begin(), Effects.end(), [](EffectStruct const & effect) { return(effect.Type().IsCloakable); })
		|| Phobos.Any_Active(&EffectTypeClass::IsCloakable));
}


/*
 * The animation shows while the object is on the map and uncloaked, and, for a
 * TemporalHidesAnim effect, not being warped out. It loops until the effect ends.
 * The animation of the object's own effect belongs to the object's current owner, so
 * the damage it deals spares that house under an AffectsAllies=no warhead. One shown again
 * after it was hidden keeps the attacker's house.
 */
void AttachedEffectsClass::Update_Anim(TechnoClass * owner, EffectStruct & effect)
{
	AttachEffectTypeClass const & type = effect.Type();
	bool const show = type.Animation != nullptr && !owner->IsInLimbo && Status_Anim_Outlasts_Cloak(owner, type.Animation)
		&& !(type.IsTemporalHidesAnim && owner->IsBeingWarpedOut);

	if (show && effect.Anim == nullptr) {
		effect.Anim = Create_Status_Anim(owner, type.Animation, effect.Attacker);
	} else if (!show) {
		Remove_Anim(effect);
	}
	if (effect.Anim != nullptr) {
		effect.Anim->IsStatusEffect = true;
	}
	if (effect.Anim != nullptr && effect.Warhead == nullptr) {
		effect.Anim->OwnerHouse = owner->House->HeapID;
	}
}


void AttachedEffectsClass::Remove_Anim(EffectStruct & effect)
{
	Remove_Status_Anim(effect.Anim);
}


bool Status_Anim_Outlasts_Cloak(TechnoClass const * owner, AnimTypeClass const * type)
{
	return(owner->Cloak == UNCLOAKED || (type != nullptr && !type->Visibility.IsDetachedOnCloak));
}


AnimClass * Create_Status_Anim(TechnoClass * owner, AnimTypeClass * type, HouseClass const * house)
{
	AnimClass * const anim = AnimClass::Held(new AnimClass(type, owner->Center_Coord()), owner);
	Track_Anim_Holder(owner);
	if (anim != nullptr) {
		anim->Attach_To(owner);
		anim->Loops = UCHAR_MAX;
		anim->IsStatusEffect = true;
		if (house != nullptr) {
			anim->OwnerHouse = house->HeapID;
		}
		anim->Set_Invoker(owner);
	}
	return(anim);
}


void Apply_Anim_Action(AnimClass * anim, unsigned action)
{
	anim->Set_Paused(action == PhobosRules::EFFECT_ANIM_PAUSED || action == PhobosRules::EFFECT_ANIM_PAUSED_TEMPORAL);
	anim->Set_Under_Temporal(action == PhobosRules::EFFECT_ANIM_TEMPORAL || action == PhobosRules::EFFECT_ANIM_PAUSED_TEMPORAL);
}


void Remove_Status_Anim(AnimClass * & anim)
{
	if (anim != nullptr) {
		if (Anims.ID(anim) < 0) {
			DebugString("AttachEffect: an animation that no longer exists was still attached.\n");
		} else {
			anim->Delete_Me();
		}
		anim = nullptr;
	}
}
