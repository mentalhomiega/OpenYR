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
#include "shieldtype.h"

class CRCEngine;
class HouseClass;
class SaveStreamClass;
class TechnoClass;
class TechnoTypeClass;
class WarheadTypeClass;


// The Phobos shield of one object: a second strength pool with its own armor, from its type's ShieldType.
class ShieldClass
{
	public:
		// Gives the object a full shield of its type's ShieldType, or none when the type names none or one of no strength.
		void Init(TechnoTypeClass const * type);
		void Serialize(SaveStreamClass & stream);
		void Compute_CRC(CRCEngine & crc) const;

		ShieldTypeClass const * Type(void) const {return(Shield_Type(TypeIndex));}
		int Type_Index(void) const {return(TypeIndex);}
		int Strength_Left(void) const {return(Strength);}

		// Whether the shield is up: it has strength left and, for a Powered shield, its object has power.
		bool Is_Active(void) const {return(TypeIndex >= 0 && Strength > 0 && IsOnline);}

		bool Is_Penetrated_By(WarheadTypeClass const * warhead) const;
		ArmorType Armor_On(TechnoTypeClass const * type) const;

		int Absorb(TechnoClass * owner, int damage, int distance, WarheadTypeClass const * warhead, TechnoClass const * source, HouseClass const * sourcehouse, bool & taken_whole);
		void Note_Hit(TechnoClass const * owner, int damage, int left, WarheadTypeClass const * warhead);
		void Apply_Warhead(TechnoClass * owner, WarheadTypeClass const * warhead);
		void AI(TechnoClass * owner);

	private:
		void Break(TechnoClass * owner, WarheadTypeClass const * warhead);
		void Respawn(TechnoClass * owner);
		void Self_Heal(TechnoClass * owner);
		void Update_Online(TechnoClass const * owner);
		PhobosRules::FrameTimer & Running_Timer(void) {return(Strength > 0 ? HealTimer : RespawnTimer);}

		int TypeIndex = -1;
		int Strength = 0;
		bool IsOnline = true;
		bool IsHealingEnabled = true;
		PhobosRules::FrameTimer RespawnTimer;
		PhobosRules::FrameTimer HealTimer;
		// Running while a hit holds back the respawn or self-healing for its RestartInCombatDelay.
		PhobosRules::FrameTimer RespawnCombatTimer;
		PhobosRules::FrameTimer HealCombatTimer;
};
