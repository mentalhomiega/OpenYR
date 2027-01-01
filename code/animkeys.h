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

#include "keyframes.h"
#include "keytable.h"

#include <optional>
#include <vector>

class AnimTypeClass;

/*
 * The Phobos keys of an animation type (art.ini), and the sections of the rules that hold their defaults. An optional key that is
 * absent takes its default from those sections, or leaves the animation as it is without the key.
 */

// Who sees the animation.
struct AnimVisibilityKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("VisibleTo", self.VisibleTo);
		visit("VisibleTo.ConsiderInvokerAsOwner", self.IsInvokerOwner);
		visit("RestrictVisibilityIfCloaked", self.IsHiddenWithCloaked);
		visit("DetachOnCloak", self.IsDetachedOnCloak);
		visit("Translucency.Cloaked", self.CloakedTranslucency);
	}

	bool Is_For_All(void) const {return(VisibleTo.Flags == PhobosRules::HOUSE_ALL && !IsHiddenWithCloaked);}

	KeyTable::HouseFlags VisibleTo;
	bool IsInvokerOwner = false;
	bool IsHiddenWithCloaked = false;
	bool IsDetachedOnCloak = true;

	// Translucency and Translucency.Cloaked with their keyframes; the second replaces the first on a cloaked object. The single
	// number of Translucency is read by the type itself.
	Keyframes Translucency;
	Keyframes CloakedTranslucency;
};


// [CombatDamage] and [General]
struct AnimCombatDefaults
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("AnimDamage.DealtByInvoker", self.IsDealtByInvoker);
		visit("AnimDamage.ApplyFirepowerMult", self.IsFirepowerUsed);
	}

	bool IsDealtByInvoker = false;
	bool IsFirepowerUsed = false;
};

struct AnimGeneralDefaults
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("AnimCraterDestroyTiberium", self.IsTiberiumDestroyed);
	}

	bool IsTiberiumDestroyed = true;
};

struct AnimDefaults
{
	AnimCombatDefaults Combat;
	AnimGeneralDefaults General;

	void Read(CCINIClass const & ini)
	{
		KeyTable::Read(Combat, ini, "CombatDamage");
		KeyTable::Read(General, ini, "General");
	}

	template<class S>
	void Serialize(S & stream)
	{
		KeyTable::Serialize(Combat, stream);
		KeyTable::Serialize(General, stream);
	}
};


// Whose damage the animation deals, and how often.
struct AnimDamageKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("Damage.DealtByInvoker", self.IsDealtByInvoker);
		visit("Damage.ApplyOncePerLoop", self.IsOncePerLoop);
		visit("Damage.ApplyFirepowerMult", self.IsFirepowerUsed);
	}

	std::optional<bool> IsDealtByInvoker;
	bool IsOncePerLoop = false;
	std::optional<bool> IsFirepowerUsed;
};
