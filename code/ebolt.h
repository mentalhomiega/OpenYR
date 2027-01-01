/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "coord.h"
#include "rgb.h"

#include <optional>

template<class T> class DynamicVectorClass;
class ParticleSystemTypeClass;
class TechnoClass;
class WeaponTypeClass;

// How a bolt looks that no weapon fires, as the keys of a Phobos laser trail say.
struct EBoltLookType
{
	// The strands with a colour of their own, and those that are not drawn.
	std::optional<RGBClass> Colors[3];
	bool IsHidden[3] = {};
	bool IsAlternateColor = false;
	int Arcs = 8;
	int ZAdjust = 0;
};


/*
 * An electric bolt, as Yuri's Revenge draws for an IsElectricBolt=yes weapon: three jagged
 * strands between the mounting and the target, redrawn with fresh jitter every frame for 17
 * frames. A bolt fired by a vehicle follows the vehicle's mounting while it lasts.
 */
class EBoltClass
{
	public:
		EBoltClass(void);
		~EBoltClass(void);

		void Fire(Coord const & start, Coord const & end, int zadjust, ParticleSystemTypeClass const * sparks);
		void Set_Owner(TechnoClass * owner, int weapon);

		/*
		 * Fires a bolt for the weapon from start to end and returns it. The bolt takes the weapon's
		 * alternate color, emissive strength and sparks. It has no owner until the caller sets one.
		 */
		static EBoltClass * Fire_For_Weapon(WeaponTypeClass const * weapon, Coord const & start, Coord const & end, int zadjust);

		// Fires a bolt with that look, for duration frames of 1 to 31 and without sparks.
		static void Fire_Look(EBoltLookType const & look, Coord const & start, Coord const & end, int duration);

		static void Update_All(void);
		static void Draw_All(void);
		static void All_Clear(void);
		static void Detach(TechnoClass const * owner);
		unsigned char Emissive_Strength(void) const { return(EmissiveStrength); }

	private:
		void Draw_It(void) const;

		Coord Start;
		Coord End;

		// Depth bias of the starting end, so a bolt leaving a tall structure sorts against it.
		int ZAdjust;

		// Seed for the sway of the first split; it steps once per game frame.
		int Sway;

		TechnoClass * Owner;
		int WeaponSlot;

		// Halved every game frame; the bolt is removed when it reaches zero.
		int Lifetime;

		bool IsAlternateColor;

		// The strand colours the weapon sets (Bolt.Color1 to Bolt.Color3); bit n of the mask marks strand n as set. Not saved.
		int ColorMask;
		RGBClass Colors[3];

		// Mask strength of the bolt's strands; set by the weapon that fired it. Not saved.
		unsigned char EmissiveStrength;

		// The Bolt keys of the weapon (Phobos): the strands not drawn, how often the line is split, and whether the start
		// follows the firer, where a bolt without the key does for a vehicle. Not saved.
		int HiddenStrands;
		int Arcs;
		std::optional<bool> IsFollowing;
		// The place in the burst of the shot, so that the bolt keeps to its side of the firer.
		int OwnerBurst;

	public:
		static DynamicVectorClass<EBoltClass *> Bolts;

		friend class TechnoClass;
		friend class BulletClass;
};
