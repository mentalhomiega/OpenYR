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

#include "coord.h"
#include "phobosrules.h"
#include "trajmath.h"
#include "typelist.h"

#include <map>
#include <memory>
#include <optional>
#include <vector>

class AnimTypeClass;
class BulletClass;
class CCINIClass;
class CRCEngine;
class CellClass;
class HouseClass;
class SaveStreamClass;
class TechnoClass;
class WarheadTypeClass;


// The Trajectory key of a projectile (Phobos). The numbers are saved.
enum class TrajectoryKind : int {STRAIGHT, BOMBARD, PARABOLA};


// The Trajectory.* keys of a projectile type (Phobos). Distances are in leptons.
struct TrajectoryRules
{
	TrajectoryKind Kind = TrajectoryKind::STRAIGHT;
	double Speed = 100.0;

	// Keys that every kind has under its own name.
	int DetonationDistance = 102;
	int TargetSnapDistance = 128;
	bool IsLeadTimeCalculate = false;
	TrajMath::Place OffsetCoord = TrajMath::Place(0, 0, 0);
	double RotateCoord = 0.0;
	bool IsMirrorCoord = true;
	bool IsUseDisperseBurst = false;
	TrajMath::Place AxisOfRotation = TrajMath::Place(0, 0, 1);

	// Straight and Bombard.
	bool IsSubjectToGround = false;
	// Bombard and Parabola: -1 for none.
	int DetonationHeight = -1;

	struct StraightRules
	{
		bool IsApplyRangeModifiers = false;
		bool IsPassThrough = false;
		bool IsPassDetonate = false;
		WarheadTypeClass * PassDetonateWarhead = nullptr;
		int PassDetonateDamage = 0;
		int PassDetonateDelay = 1;
		int PassDetonateInitialDelay = 0;
		bool IsPassDetonateLocal = false;
		int ProximityImpact = 0;
		WarheadTypeClass * ProximityWarhead = nullptr;
		int ProximityDamage = 0;
		int ProximityRadius = 179;
		bool IsProximityDirect = false;
		bool IsProximityMedial = false;
		bool IsProximityAllies = false;
		bool IsProximityFlight = false;
		bool IsThroughVehicles = true;
		bool IsThroughBuilding = true;
		int ConfineAtHeight = 0;
		double EdgeAttenuation = 1.0;
		double CountAttenuation = 1.0;
	} Straight;

	struct BombardRules
	{
		double Height = 0.0;
		double FallPercent = 1.0;
		double FallPercentShift = 0.0;
		int FallScatterMax = 0;
		int FallScatterMin = 0;
		bool IsFallScatterLinear = false;
		// 0 for the speed of the projectile.
		double FallSpeed = 0.0;
		bool IsEarlyDetonation = false;
		bool IsFreeFallOnTarget = true;
		bool IsNoLaunch = false;
		TypeList<AnimTypeClass const *> TurningPointAnims;
	} Bombard;

	struct ParabolaRules
	{
		TrajMath::ParabolaMode OpenFireMode = TrajMath::ParabolaMode::SPEED;
		int ThrowHeight = 600;
		double LaunchAngle = 30.0;
		double DetonationAngle = -90.0;
		int BounceTimes = 0;
		bool IsBounceOnWater = false;
		bool IsBounceDetonate = false;
		double BounceAttenuation = 0.8;
		double BounceCoefficient = 0.8;
	} Parabola;

	double Fall_Speed(void) const;
	void Compute_CRC(CRCEngine & crc) const;
	void Serialize(SaveStreamClass & stream);

	// Reads the keys of a projectile's section; a section without a Trajectory leaves the rules as they are.
	static void Read_INI(std::optional<TrajectoryRules> & rules, CCINIClass const & ini, char const * section);

	private:
		void Read_Common(CCINIClass const & ini, char const * section);
		void Read_Straight(CCINIClass const & ini, char const * section);
		void Read_Bombard(CCINIClass const & ini, char const * section);
		void Read_Parabola(CCINIClass const & ini, char const * section);
};


/*
 * The flight of one projectile along its type's trajectory. The game moves the projectile by its Velocity each frame
 * as it does any other, without gravity; the trajectory sets that velocity and says when the projectile goes off.
 */
class TrajectoryClass
{
	public:
		explicit TrajectoryClass(BulletClass & bullet) : Bullet(bullet) {}
		virtual ~TrajectoryClass(void) = default;
		TrajectoryClass(TrajectoryClass const &) = delete;
		TrajectoryClass & operator = (TrajectoryClass const &) = delete;

		static std::unique_ptr<TrajectoryClass> Create(BulletClass & bullet);
		// Carries the flight of a projectile, or the absence of one, to or from a save game.
		static void Serialize_For(BulletClass & bullet, SaveStreamClass & stream);

		// The projectile has just been placed on the map.
		void Launch(void);
		// The work of one frame before the projectile moves. Returns true when it is to go off where it is.
		bool AI(void);
		// The projectile is about to go off.
		virtual void Prepare_Detonation(void) = 0;
		// Whether the projectile goes through bridge decks.
		virtual bool Skips_Bridges(void) const {return(false);}

		// The state that decides the rest of the flight, for the sync check.
		virtual unsigned int Add_To_Hash(unsigned int hash) const;

		// TargetSnapDistance has moved the projectile to its target, so that the blast belongs there.
		bool IsSnappedToTarget = false;

	protected:
		virtual void Init_Launch(void) {}
		// Gives the projectile its velocity.
		virtual void Open_Fire(void) = 0;
		virtual bool Flight_AI(void) = 0;
		// Whether the launch waits two frames to see how the target moves.
		virtual bool Waits_For_Lead(void) const;
		virtual void Serialize(SaveStreamClass & stream);

		TrajectoryRules const & Rules(void) const;
		HouseClass * Owner(void) const;
		double Gravity(void) const;
		double Direction_Of_Fire(Coord const & source, Coord const & target) const;
		// The aim point after OffsetCoord and the scatter of an inaccurate projectile.
		Coord Adjusted_Aim(Coord const & source, Coord const & target, double angle) const;
		TrajMath::Vector Velocity(void) const;
		void Set_Velocity(TrajMath::Vector const & velocity);
		void Scale_Velocity(double share);
		void Turn_For_Burst(double angle, double degrees_per_half_turn = 180.0);
		Coord Next_Position(void) const;
		// Moves the projectile to its target when that is no further than TargetSnapDistance.
		bool Snap_To_Target(void);

		BulletClass & Bullet;
		Coord OffsetCoord;
		// Where the target was at the last look.
		Coord LastTargetCoord;
		int CurrentBurst = 0;
		int CountOfBurst = 0;
		// 2 before the first look at the target, 1 before the launch, 0 in flight.
		int LaunchWait = 0;
};


// Adds the state of every projectile with a trajectory that is in flight to a hash; without one it stays the same.
unsigned int Hash_Trajectories(unsigned int hash);


class StraightTrajectoryClass final : public TrajectoryClass
{
		typedef TrajectoryClass BASECLASS;

	public:
		explicit StraightTrajectoryClass(BulletClass & bullet) : BASECLASS(bullet) {}

		virtual void Prepare_Detonation(void) override;
		virtual bool Skips_Bridges(void) const override {return(!Rules().IsSubjectToGround);}
		virtual unsigned int Add_To_Hash(unsigned int hash) const override;

	protected:
		virtual void Init_Launch(void) override;
		virtual void Open_Fire(void) override;
		virtual bool Flight_AI(void) override;
		virtual void Serialize(SaveStreamClass & stream) override;

	private:
		double Climb(Coord const & source, Coord const & target) const;
		bool Has_Arrived(void);
		void Slow_For_Obstacle(void);
		std::optional<double> Obstacle_Distance(bool checks_objects);
		bool Is_Blocked_In(CellClass const & cell);
		void Strike_Obstacle(void);
		void Pass_Blast(void);
		std::vector<TechnoClass *> Objects_Beside_Path(void) const;
		void Proximity_Blasts(void);
		void Strike(TechnoClass * techno);
		void Lose_Damage(void);
		int Damage_At(int damage, TechnoClass const * techno, bool is_own) const;
		bool Keep_Height(void);

		int DetonationDistance = 0;
		int PassDetonateDamage = 0;
		PhobosRules::FrameTimer PassDetonateTimer;
		int ProximityImpact = 0;
		int ProximityDamage = 0;
		int RemainingDistance = 1;
		// The projectile has met something in its way and goes off in the next frame.
		bool IsBlocked = false;
		// The object it met, known only during the frame it met it.
		TechnoClass * Obstacle = nullptr;
		// The objects struck of late, by their number, with the frames for which they are not struck again.
		std::map<int, int> Struck;
		double FirepowerMultiplier = 1.0;
		int AttenuationRange = 0;
};


class BombardTrajectoryClass final : public TrajectoryClass
{
		typedef TrajectoryClass BASECLASS;

	public:
		explicit BombardTrajectoryClass(BulletClass & bullet) : BASECLASS(bullet) {}

		virtual void Prepare_Detonation(void) override {Snap_To_Target();}
		virtual bool Skips_Bridges(void) const override {return(!Rules().IsSubjectToGround);}
		virtual unsigned int Add_To_Hash(unsigned int hash) const override;

	protected:
		virtual void Init_Launch(void) override;
		virtual void Open_Fire(void) override;
		virtual bool Flight_AI(void) override;
		virtual bool Waits_For_Lead(void) const override;
		virtual void Serialize(SaveStreamClass & stream) override;

	private:
		void Aim(void);
		Coord Turning_Point(void);
		Coord Lead_Offset(void) const;
		bool Has_Arrived(void) const;
		bool Has_Fallen(void);
		void Climb_AI(void);
		void Start_Fall(void);
		void Turn_At(Coord const & place);

		double Height = 0.0;
		double FallPercent = 0.0;
		bool IsFalling = false;
		bool IsToFall = false;
		int RemainingDistance = 1;
		Coord InitialTargetCoord;
		double FireAngle = 0.0;
};


class ParabolaTrajectoryClass final : public TrajectoryClass
{
		typedef TrajectoryClass BASECLASS;

	public:
		explicit ParabolaTrajectoryClass(BulletClass & bullet) : BASECLASS(bullet) {}

		virtual void Prepare_Detonation(void) override;
		virtual unsigned int Add_To_Hash(unsigned int hash) const override;

	protected:
		virtual void Init_Launch(void) override;
		virtual void Open_Fire(void) override;
		virtual bool Flight_AI(void) override;
		virtual void Serialize(SaveStreamClass & stream) override;

	private:
		TrajMath::ParabolaShot Shot(void) const;
		bool Has_Arrived(void) const;
		bool Bounce(CellClass const & cell);
		TrajMath::Vector Ground_Normal(CellClass const & cell) const;
		bool Fall_AI(bool has_bounced);
		void Meet_Ground(double share);

		int BouncesLeft = 0;
		bool IsToDetonate = false;
		bool IsToBounce = false;
		// Whether it is fast enough to cross a cell in a frame.
		bool IsFast = false;
		TrajMath::Vector ImpactVelocity = TrajMath::Vector(0.0, 0.0, 0.0);
};
