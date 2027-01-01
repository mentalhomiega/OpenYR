/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "armor.hh"
#include "phobosrules.h"
#include "point.h"
#include "rect.h"
#include "shieldtype.h"

class AbstractClass;
class AnimClass;
class AnimTypeClass;
class CRCEngine;
class HouseClass;
class SaveStreamClass;
class TechnoClass;
class TechnoTypeClass;
class WarheadTypeClass;
class WeaponTypeClass;


// A warhead's Shield.Respawn.* or Shield.SelfHealing.* override, in force while its duration runs.
struct ShieldModifier
{
	PhobosRules::FrameTimer Duration;
	double Amount = 0.0;
	int Rate = 0;
	bool IsRestartInCombat = true;
	int RestartInCombatDelay = 0;
	// Respawn only.
	TypeList<AnimTypeClass const *> Anim;
	WeaponTypeClass * Weapon = nullptr;

	template<class STREAM>
	void Serialize(STREAM & stream)
	{
		stream.Serialize(Duration);
		stream.Serialize(Amount);
		stream.Serialize(Rate);
		stream.Serialize(IsRestartInCombat);
		stream.Serialize(RestartInCombatDelay);
		stream.Serialize(Anim);
		stream.Serialize(Weapon);
	}
};


// The Phobos shield of one object: a second strength pool with its own armor, from its type's ShieldType.
class ShieldClass
{
	public:
		// Gives the object a full shield of its type's ShieldType, or none when the type names none or one of no strength.
		void Init(TechnoTypeClass const * type);
		void Serialize(SaveStreamClass & stream);
		void Compute_CRC(CRCEngine & crc) const;
		// Forgets a removed animation.
		void Detach(AbstractClass const * target);
		// The object leaves the map: its idle animation goes.
		void Limbo(void);

		ShieldTypeClass const * Type(void) const {return(Shield_Type(TypeIndex));}
		int Current_Strength(void) const {return(Strength);}

		int Strength_Left(void) const {return(Strength);}

		// Whether the shield is up: it has strength left and, for a Powered shield, its object has power.
		bool Is_Active(void) const {return(TypeIndex >= 0 && Strength > 0 && IsOnline);}
		// Whether the shield is down and nothing brings it back: no Respawn, and no warhead override of it.
		bool Is_Broken_And_Non_Respawning(void) const;

		bool Is_Penetrated_By(WarheadTypeClass const * warhead) const;
		ArmorType Armor_On(TechnoTypeClass const * type) const;

		int Absorb(TechnoClass * owner, int damage, int distance, WarheadTypeClass const * warhead, TechnoClass const * source, HouseClass const * sourcehouse, bool & taken_whole);
		void Note_Hit(TechnoClass const * owner, int damage, int left, WarheadTypeClass const * warhead);
		void Apply_Warhead(TechnoClass * owner, WarheadTypeClass const * warhead);
		// Removes, attaches and retimes the shield as the warhead's Shield.* keys say, for an object it hits.
		void Apply_Modifiers(TechnoClass * owner, WarheadTypeClass const * warhead);
		void AI(TechnoClass * owner);

		// The object that replaces this one by deploying or undeploying, or the same object after a type conversion,
		// takes over the old object's shield as its type allows. owner is the object that now holds this shield.
		void Take_Over(TechnoClass * owner, ShieldClass & old, bool conversion);
		void Convert(TechnoClass * owner);

		// Adds the tint the shield gives its object, for the local player's view.
		void Add_Tint(TechnoClass const * owner, PhobosRules::TintAmount & total) const;

		// Draw the strength bar of the object, below the health bar for an object that is not a building and beside it
		// for a building. start is the first pip of a building's bar.
		bool Is_Bar_Shown(void) const;
		void Draw_Bar(TechnoClass const * owner, Point2D const & point, Rect const & cliprect) const;

		bool Has_Idle_Anim(void) const {return(IdleAnim != nullptr);}
		void Draw_Building_Bar(Point2D const & start, int length, Rect const & cliprect) const;

	private:
		void Break(TechnoClass * owner, WarheadTypeClass const * warhead);
		void Respawn(TechnoClass * owner);
		void Self_Heal(TechnoClass * owner);
		void Update_Online(TechnoClass const * owner);
		void Update_Idle_Anim(TechnoClass * owner);
		void End_Modifiers(void);
		void Set_Respawn(ShieldModifierRules const & rules);
		void Set_Self_Healing(ShieldModifierRules const & rules);
		void Attach(TechnoClass * owner, int type_index);
		void Remove(TechnoClass * owner);
		PhobosRules::FrameTimer & Running_Timer(void) {return(Strength > 0 ? HealTimer : RespawnTimer);}

		int TypeIndex = -1;
		int Strength = 0;
		bool IsOnline = true;
		bool IsHealingEnabled = true;
		// Whether a warhead's Shield.AttachTypes gave the shield, which decides whether it moves with its object by default.
		bool IsAttached = false;
		// The frame the shield last broke, for Shield.MinimumReplaceDelay.
		int BreakFrame = 0;
		PhobosRules::FrameTimer RespawnTimer;
		PhobosRules::FrameTimer HealTimer;
		// Running while a hit holds back the respawn or self-healing for its RestartInCombatDelay.
		PhobosRules::FrameTimer RespawnCombatTimer;
		PhobosRules::FrameTimer HealCombatTimer;
		ShieldModifier RespawnModifier;
		ShieldModifier HealModifier;
		// The looping animation of the shield's IdleAnim keys, or null.
		AnimClass * IdleAnim = nullptr;
};
