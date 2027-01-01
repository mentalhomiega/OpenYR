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
#include "stage.h"

template<class T> class DynamicVectorClass;
class HouseClass;
class WeaponTypeClass;

class AbstractClass;
class TechnoClass;
class TechnoTypeClass;
class WeaponTypeClass;


class LaserDrawClass : public StageClass
{
	public:
		LaserDrawClass(Coord start, Coord end, int zadjust,
			RGBClass inner_color, RGBClass outer_color, RGBClass outer_spread,
			int duration, bool blinks, bool fades, float start_intensity, float end_intensity);
		~LaserDrawClass(void);

		void Draw_It(void);
		void AI(void);

	private:
		void Draw_House_Color(void);
		float Current_Intensity(void);

	public:

		static void Update_All(void);
		static void All_Clear(void);
		static void Draw_All(void);

		// Has the ends that LaserPositionUpdate of the weapon names follow the firer and the target.
		void Follow_Objects(TechnoClass * firer, AbstractClass * target, int which, WeaponTypeClass const & weapon);
		// Ends the following of an object that goes away.
		static void Detach(TechnoClass const * object);

	public:
		/*
		 * This is how many pairs of lines a house colored beam is drawn with, counting out from its path.
		 * The code that fires the beam sets it: 2 for a unit's house colored weapon, 3 for a Prism Tower
		 * and 5 for a Prism Tower that is being supported. An ordinary beam does not read it.
		 */
		int Thickness;

		/*
		 * If the beam belongs to a house colored weapon, then this flag will be true. It is drawn thick,
		 * as pairs of lines in the house's laser color, rather than as a thin core with a glow.
		 */
		bool IsHouseColor;

		/*
		 * If the beam is a Prism Tower's that other towers are supporting, then this flag will be true.
		 * The beam starts at twice the house color instead of half of it.
		 */
		bool IsSupported;

		/*
		 * These are the world coordinates of the two ends of the beam. Neither end follows
		 * the object that fired or the object that was hit, so the beam stays where it was
		 * first drawn for the whole of its short life, unless Follow_Objects says otherwise.
		 */
		Coord Start;
		Coord End;

		// What the two ends follow. The start keeps its distance from the mounting, which for a disk laser is the ring's center.
		TechnoClass * Firer = nullptr;
		TechnoClass * Target = nullptr;
		// The type whose change ends the following, for LaserPositionUpdate.StopOnFirerConvert.
		TechnoTypeClass const * FirerType = nullptr;
		int FirerWeapon = 0;
		int FirerBurst = 0;
		Coord FirerOffset;

		/*
		 * This is the depth bias applied to the starting end of the beam, so that a shot
		 * leaving a muzzle above or below the firing object's own render row still sorts
		 * correctly against it.
		 */
		int ZAdjust;

		// Mask strength of the beam's core line; set by the weapon that fired it. Not saved.
		unsigned char EmissiveStrength;

		// The width of the beam's core in pixels, from the weapon's LaserThickness (Ares). 1 draws the stock single line.
		int CoreThickness;

		/*
		 * This is the color of the beam's thin core, drawn as a single line from one end to
		 * the other.
		 */
		RGBClass InnerColor;

		/*
		 * This is the color of the beam's outer glow -- two further lines drawn a pixel to
		 * either side of the core. If it is black, then the beam has no glow at all.
		 */
		RGBClass OuterColor;

		/*
		 * This is how far each channel of the glow color may stray from OuterColor. A fresh
		 * deviation is rolled every frame, which is what makes the glow shimmer.
		 */
		RGBClass OuterSpread;

		/*
		 * This is the lifetime of the beam, expressed in game frames. The beam deletes
		 * itself once its animation stage reaches this value.
		 */
		int Duration;

		/*
		 * If this beam should flicker on and off as it ages, then this flag will be true.
		 */
		bool Blinks;

		/*
		 * This is the current phase of a blinking beam, toggled every frame. While it is
		 * true the beam draws nothing at all, which is what produces the flicker.
		 */
		bool BlinkState;

		/*
		 * If the beam's intensity should slide from StartIntensity to EndIntensity across
		 * its life, then this flag will be true. Otherwise it draws at full intensity.
		 */
		bool Fades;

		/*
		 * These are the intensities the beam is drawn at when it is created and when it
		 * expires (0 - 1). They are interpolated over the beam's duration, but only when
		 * the Fades flag is set.
		 */
		float StartIntensity;
		float EndIntensity;

		/*
		 * This is the master list of every beam that is currently active. A beam adds
		 * itself here when it is created and removes itself when it is deleted, so the
		 * update and draw passes need no other bookkeeping.
		 */
		static DynamicVectorClass<LaserDrawClass *> LaserDraws;
};


/*
 * Sets the inner and outer colors of a beam fired by the weapon. A house colored weapon uses the
 * house's laser color inside and half of that outside; any other weapon uses its own colors.
 */
void Weapon_Beam_Colors(WeaponTypeClass const * weapon, HouseClass const * house, RGBClass & inner, RGBClass & outer);
