/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "effecttype.h"
#include "point.h"

#include <vector>

class AbstractClass;
class AnimClass;
class CRCEngine;
class FootClass;
class HouseClass;
class SaveStreamClass;
class TechnoClass;
class WarheadTypeClass;
class WeaponTypeClass;


// Whether a weapon's AttachEffect.Required* and Disallowed* keys let the firer shoot at the target.
bool Effect_Requirements_Allow(EffectRequirementRules const & rules, WarheadTypeClass const * warhead, TechnoClass const * firer, AbstractClass const * target);


// The Phobos attached effect instances on one object (AttachEffectTypes), apart from the Ares AttachEffect ones.
class PhobosEffectsClass
{
	public:
		// For a weapon fired at the object or a warhead that hits it: attaches AttachEffect.AttachTypes, then removes
		// AttachEffect.RemoveTypes and the types in AttachEffect.RemoveGroups.
		void Apply_Hit(TechnoClass * owner, EffectAttachRules const & rules, TechnoClass * invoker, HouseClass * invoker_house, AbstractClass const * source);

		void AI(TechnoClass * owner);
		void Limbo(TechnoClass * owner);
		// Sets off the ExpireWeapon of every effect that fires on death; call it once, as the object dies.
		void Destroyed(TechnoClass * owner);
		void Revenge(TechnoClass * owner, TechnoClass * source, WarheadTypeClass const * warhead) const;
		void Reflect(TechnoClass * owner, int damage, WarheadTypeClass const * warhead, TechnoClass * source, HouseClass const * source_house);
		void Clear(void);
		// The object changed type where it stands: ends the effects its new type cannot hold or keep, and attaches the
		// new type's own.
		void Convert(TechnoClass * owner);
		// This object replaces another by deploying or undeploying: takes the effects the other holds that may move.
		void Take_Over(TechnoClass * owner, TechnoClass * from);
		// Adds the tint the active effects give the object, for the local player's view.
		void Add_Tint(TechnoClass const * owner, PhobosRules::TintAmount & total) const;
		void Detach(TechnoClass const * owner, AbstractClass const * target);
		void Serialize(SaveStreamClass & stream);
		void Compute_CRC(CRCEngine & crc) const;

		bool Is_Empty(void) const {return(Effects.empty());}

		// The object fired a shot, for DiscardOn=firing.
		void Note_Fired(void);
		// The object took damage from that house, for DiscardOn=receiveddamage.
		void Note_Damaged(TechnoClass const * owner, HouseClass const * source_house);
		void Note_Owner_Change(TechnoClass const * owner, bool was_human, bool is_human);
		// The object has a new owner: attaches its country's effects with AttachEffect.AttachOnOwnerChange.
		void Owner_Changed(TechnoClass * owner);

		// The product of the member over the active effects. ArmorMultiplier leaves out the effects whose multiplier
		// depends on the hit; Hit_Armor_Multiplier gives those.
		double Product(double EffectTypeClass::* member) const;
		// The armor multiplier of the effects limited by warhead, chance, delay or house for one hit that lands; a
		// multiplier that applies starts its ArmorMultiplier.Delay and plays its HitAnim.
		double Hit_Armor_Multiplier(TechnoClass * owner, WarheadTypeClass const * warhead, HouseClass const * attacker);
		bool Any_Active(bool EffectTypeClass::* member) const;
		bool Has_Active(char const * type_name) const;
		int Weapon_Range(int range, WeaponTypeClass const * weapon) const;
		// A critical hit chance after the Crit.Multiplier and Crit.ExtraChance of the active effects that allow the warhead.
		double Crit_Chance(double chance, WarheadTypeClass const * warhead) const;
		bool Meets_Requirements(EffectRequirementRules const & rules, TechnoClass const * firer, AbstractClass const * source) const;
		// The LaserTrail.Type of each instance that has one, in instance order, working or not.
		std::vector<int> Laser_Trail_Types(void) const;

	private:
		struct EffectStruct
		{
			int Type = -1;
			// Frames left; -1 lasts until the effect is removed.
			int Duration = 0;
			int DurationOverride = 0;
			// -1 for an effect that ends when its duration runs out; otherwise the frames before it comes back.
			int Delay = -1;
			int CurrentDelay = 0;
			int InitialDelay = 0;
			// -1 when a removed or discarded effect does not come back.
			int RecreationDelay = -1;
			// The frame before which a limited ArmorMultiplier does not apply again.
			int ArmorReadyFrame = 0;
			// The frame before which the effect does not reflect damage again.
			int ReflectReadyFrame = 0;
			// The object's infantry sequence when DiscardOn=sequence last tested it, or DO_NOTHING.
			int LastSequence = -1;
			int FiringCount = 0;
			int ReceivedDamageCount = 0;
			bool IsSelfOwned = false;
			bool IsInitialized = false;
			bool IsRefreshPending = false;
			bool IsDiscardPending = false;
			bool IsOnline = true;
			TechnoClass * Invoker = nullptr;
			HouseClass * InvokerHouse = nullptr;
			AbstractClass const * Source = nullptr;
			AnimClass * Anim = nullptr;

			EffectTypeClass const & Kind(void) const {return(*Effect_Type(Type));}
			bool Is_Active_Ignoring_Power(void) const;
			bool Is_Active(void) const {return(IsOnline && Is_Active_Ignoring_Power());}
			bool Has_Expired(void) const {return(Delay < 0 && Duration == 0);}
			bool Is_From(TechnoClass const * invoker, AbstractClass const * source) const {return(Invoker == invoker && Source == source);}

			template<class STREAM>
			void Serialize(STREAM & stream)
			{
				stream.Serialize(Type);
				stream.Serialize(Duration);
				stream.Serialize(DurationOverride);
				stream.Serialize(Delay);
				stream.Serialize(CurrentDelay);
				stream.Serialize(InitialDelay);
				stream.Serialize(RecreationDelay);
				stream.Serialize(ArmorReadyFrame);
				stream.Serialize(ReflectReadyFrame);
				stream.Serialize(LastSequence);
				stream.Serialize(FiringCount);
				stream.Serialize(ReceivedDamageCount);
				stream.Serialize(IsSelfOwned);
				stream.Serialize(IsInitialized);
				stream.Serialize(IsRefreshPending);
				stream.Serialize(IsDiscardPending);
				stream.Serialize(IsOnline);
				stream.Serialize(Invoker);
				stream.Serialize(InvokerHouse);
				stream.Serialize(Source);
				stream.Serialize(Anim);
			}
		};

		// The attach parameters of one AttachEffect.AttachTypes entry.
		struct AttachParams
		{
			int DurationOverride = 0;
			int Delay = -1;
			int InitialDelay = 0;
			int RecreationDelay = -1;
			int CumulativeSourceMaxCount = -1;
			bool IsCumulativeRefreshAll = false;
			bool IsCumulativeRefreshAllOnAttach = false;
			bool IsCumulativeRefreshSameSourceOnly = true;
			bool IsReplaceLongerDuration = false;
		};

		// Which instances count for a weapon's AttachEffect.Required* or Disallowed* test.
		struct InstanceFilter
		{
			TechnoClass const * Invoker;
			AbstractClass const * Source;
			unsigned Houses;
			bool IsIgnoreFromSameSource;
			bool IsSameSourceOnly;

			bool Matches(EffectStruct const & effect) const;
		};

		// An ExpireWeapon to set off once the effect list is no longer being changed.
		struct ExpireShot
		{
			WeaponTypeClass * Weapon;
			TechnoClass * Firer;
			HouseClass * House;
		};

		void Attach_List(TechnoClass * owner, EffectAttachRules const & rules, TechnoClass * invoker, HouseClass * invoker_house, AbstractClass const * source, bool self_owned, bool has_delay);
		void Attach_Country(TechnoClass * owner);
		bool Attach(TechnoClass * owner, int type, TechnoClass * invoker, HouseClass * invoker_house, AbstractClass const * source, AttachParams const & params, bool self_owned);
		void Remove_Types(TechnoClass * owner, EffectAttachRules const & rules, std::vector<int> const & types);
		int Remove_All_Of_Type(TechnoClass * owner, int type, int min_count, int max_count, std::vector<ExpireShot> & shots);
		void Update(TechnoClass * owner, EffectStruct & effect);
		void Refresh(TechnoClass * owner, EffectStruct & effect, int duration_override);
		bool Discard_Now(TechnoClass const * owner, EffectStruct const & effect) const;
		// What an object's movement or harvesting means for DiscardOn: the effect ends now, it ends on no condition
		// this frame, or the other conditions decide.
		enum FootDiscard {
			FOOT_DISCARD_NOW,
			FOOT_DISCARD_NEVER,
			FOOT_DISCARD_OTHER
		};
		static FootDiscard Foot_Discard(FootClass const * foot, EffectTypeClass const & type);
		static bool Target_Range_Discards(TechnoClass const * owner, EffectTypeClass const & type);
		bool Reset_If_Recreatable(EffectStruct & effect);
		void Update_Anim(TechnoClass * owner, EffectStruct & effect, bool warped);
		void Update_Cumulative_Anim(TechnoClass * owner, EffectStruct & effect, bool warped);
		bool Anim_Shows(TechnoClass const * owner, EffectStruct const & effect, AnimTypeClass const * anim, bool warped) const;
		bool Anim_Hidden_By_Other(EffectTypeClass const & type) const;
		Point2D Anim_Offset(EffectTypeClass const & type) const;
		// An effect that ends hands its cumulative animation to another active instance of its type.
		void Hand_On_Anim(EffectStruct & ending);
		int Active_Count(int type) const;
		bool Any_Active_Discard(unsigned condition) const;
		bool Has_Effects(std::vector<int> const & types, bool require_all, std::vector<int> const & min_counts, std::vector<int> const & max_counts, InstanceFilter const & filter) const;
		void Add_Expire_Shot(TechnoClass * owner, EffectStruct const & effect, unsigned trigger, std::vector<ExpireShot> & shots, bool ignore_count) const;
		static bool Shot_Owner(TechnoClass * owner, EffectStruct const & effect, bool use_invoker, unsigned houses, HouseClass const * target_house, TechnoClass * & firer, HouseClass * & house);
		static void Fire_Expire_Shots(TechnoClass * owner, std::vector<ExpireShot> const & shots);

		std::vector<EffectStruct> Effects;

		// Whether the object's own and its country's AttachEffect.AttachTypes have been attached; they are attached on its
		// first AI frame.
		bool IsSelfAttached = false;
		// An effect was attached or restarted, and the object's tag has not been told yet (the Phobos trigger event 606).
		bool IsAttachUnannounced = false;
};
