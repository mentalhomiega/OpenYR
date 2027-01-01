/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

#pragma once

#include "rules.h"
#include "techtype.h"

#include "aircraft.hh"


/****************************************************************************
**	The various aircraft types are controlled by object types of
**	this class.
*/
class AircraftTypeClass : public TechnoTypeClass
{
		typedef TechnoTypeClass BASECLASS;

	public:

		/*
		**	This is the kind of aircraft identifier number.
		*/
		AircraftType HeapID;

		// Missile.Custom (Ares): the type flies as a launched missile with the Missile.* settings below instead of the
		// [General] ones. Every setting starts at 0, false or none, as the Ares manual gives, so a custom missile
		// never falls back to V3Rocket, DMisl or CMisl values.
		bool IsMissileCustom;
		RulesClass::RocketTypeStruct MissileFlight{.PauseFrames = 0, .TiltFrames = 0, .PitchInitial = 0.0f, .PitchFinal = 0.0f, .TurnRate = 0.0f,
			.RaiseRate = 0, .Acceleration = 0.0f, .Altitude = 0, .Damage = 0, .EliteDamage = 0, .BodyLength = 0, .IsLazyCurve = false};
		WarheadTypeClass const * MissileWarhead;
		WarheadTypeClass const * MissileEliteWarhead;

		// Missile.Weapon and Missile.EliteWeapon (Ares): the weapon whose bullet makes the blast in place of the
		// damage and warhead pair.
		WeaponTypeClass const * MissileWeapon;
		WeaponTypeClass const * MissileEliteWeapon;

		// Missile.TakeOffAnim, Missile.TrailerAnim and Missile.TrailerSeparation (Ares), for any missile type: the
		// animations by name (empty for V3TAKOFF and V3TRAIL) and the frames between trailer animations.
		std::string MissileTakeOffAnim;
		std::string MissileTrailerAnim;
		int MissileTrailerSeparation;

		// Missile.Cruise (Phobos): the missile rises straight up before it climbs, as the CMisl of [General] does. Its take-off
		// animation is played every Missile.TakeOffSeparation frames until the climb, for the CMisl as well.
		bool IsMissileCruise = false;
		int MissileTakeOffSeparation = 24;

		/*
		 * Can this aircraft lift a vehicle and ferry it elsewhere? A carryall offers the
		 * "tote" action over a friendly vehicle and carries its cargo slung underneath.
		 */
		bool IsCarryall;

		// Carryall.SizeLimit (Ares): the largest Size a carryall of this type lifts, or below 0 for any size.
		int CarryallSizeLimit;

		/*
		**	Does this aircraft have a rotor blade (helicopter) type propulsion?
		*/
		bool IsRotorEquipped;	// Is a rotor attached?

		/*
		**	Is there a custom rotor animation stage set for each facing of the aircraft?
		*/
		bool IsRotorCustom;	// Custom rotor sets for each facing?

		/*
		**	Can this aircraft land?  If it can land it is presumed to be controllable by the player.
		*/
		bool IsLandable;

		/*
		 * The animation a badly damaged or crashing aircraft leaves behind it, and the odds in percent each frame that
		 * it does so (Ares Smoke.Anim, Smoke.ChanceRed, Smoke.ChanceDead). Without Smoke.Anim the stock smoke shows.
		 */
		AnimTypeClass const * SmokeAnim;
		bool IsSmokeAnimSet;
		int SmokeChanceRed;
		int SmokeChanceDead;

		// Minutes between the rounds a UnitReload pad gives an aircraft of this type, on the aircraft's own timer, or below 0 to
		// share the pad's [General] ReloadRate passes (Ares ReloadRate).
		double ReloadRate;

		/*
		 * Is this aircraft a fighter? A fighter that attacks with a guided weapon fires as it
		 * passes the target and flies on, where other aircraft stop and hover to fire.
		 * (Rules key Fighter.)
		 */
		bool IsFighter;

		/*
		 * Can this aircraft only land on its docking structures? An airport bound aircraft
		 * with no structure to land on crashes, and it never settles on open ground.
		 * (Rules key AirportBound.)
		 */
		bool IsAirportBound;

		// ExtendedAircraftMissions and its sub-keys (Phobos): 1 or 0 when set, -1 for the [General] value, or for ExtendedAircraftMissions
		// itself in the sub-keys' case. ExtendedAircraftMissions.UnlandDamage is held in UnlandDamage when IsUnlandDamageSet.
		int ExtendedMissions;
		int ExtendedMissionsSmoothMoving;
		int ExtendedMissionsEarlyDescend;
		int ExtendedMissionsRearApproach;
		int UnlandDamage;
		bool IsUnlandDamageSet;
		bool Extended_Missions(void) const;
		bool Extended_Smooth_Moving(void) const;
		bool Extended_Early_Descend(void) const;
		bool Extended_Rear_Approach(void) const;
		bool Extended_Fast_Scramble(void) const;
		int Unland_Damage(void) const;

		/*
		 * Is this aircraft exempt from being removed when it flies off the map? A fly by
		 * aircraft crosses the map without stopping, and a fly back aircraft returns to the
		 * map after leaving it. (Rules keys FlyBy and FlyBack.)
		 */
		bool IsFlyBy;
		bool IsFlyBack;

		// CrashSpin= (Ares): when false, a crashing aircraft falls without rolling or pitching.
		bool IsCrashSpin;

		/*
		 * The animation this aircraft leaves behind it, such as a missile's smoke, and the
		 * number of frames between one puff and the next. (Art keys Trailer and SpawnDelay.)
		 */
		AnimTypeClass const * Trailer;
		int SpawnDelay;

		AircraftTypeClass(char const * ininame = NULL);
		virtual ~AircraftTypeClass(void) override;
		virtual bool Can_Attack_Move(void) const override;

		virtual ClassID Class_ID(void) const override;

		virtual void Serialize(SaveStreamClass & stream) override;
		virtual void Post_Load(void) override;

		virtual RTTIType Fetch_RTTI(void) const override {return(RTTI_AIRCRAFTTYPE);}
		virtual void Compute_CRC(CRCEngine & crc) const override;
		virtual int Fetch_Heap_ID(void) const override {return(HeapID);}

		static AircraftTypeClass * Find_Or_Make(char const * name);
		static AircraftType From_Name(char const * name);
		static void Init(TheaterType ) {};
		static void One_Time(void);

		virtual bool Read_INI(CCINIClass const & ini) override;
		virtual Point3D Lepton_Dimensions(void) const override;
		virtual bool Create_And_Place(Cell const & cell, HouseClass * house = NULL) const override;
		virtual ObjectClass * Create_One_Of(HouseClass * house) const override;
		virtual Cell const * Occupy_List(bool placement=false) const override;

		static void const * LRotorData;
		static void const * RRotorData;
};
