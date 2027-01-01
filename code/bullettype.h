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

#include "objtype.h"
#include "projectilekeys.h"
#include "trajectory.h"

#include <optional>
#include <vector>

#include "bullet.hh"
#include "scheme.hh"


class WeaponTypeClass;
class AnimTypeClass;
class ParticleSystemTypeClass;
class HouseClass;
class Cell;


/***************************************************************************
**	Bullets and other projectiles need some specific information according
**	to their type.
*/
class BulletTypeClass : public ObjectTypeClass
{
		typedef ObjectTypeClass BASECLASS;

	public:

		/*
		 * If this projectile bursts in the air above its target rather than diving into it,
		 * then this flag will be true. An airburst holds its altitude to the end and ignores
		 * height when measuring the distance left, so a cluster carrier splits high up.
		 */
		bool IsAirburst;

		/*
		 * If this projectile drifts toward its target rather than plummeting, then this flag
		 * will be true. A floater falls under half the rule gravity, both in flight and when
		 * the firing routines work out the launch pitch and speed needed to reach the target.
		 */
		bool IsFloater;

		/*
		 * A weapon firing this projectile gains range when its firer stands above the target, as
		 * the [ElevationModel] rules set out (BulletTypeClass::SubjectToElevation).
		 */
		bool IsSubjectToElevation;

		/*
		**	Does this bullet type fly over walls?
		*/
		bool IsHigh;

		// A SubjectToCliffs projectile stops at a cliff it flies into, and a SubjectToWalls one at a wall.
		bool IsSubjectToCliffs;
		bool IsSubjectToWalls;

		// SubjectToGround (Phobos): a weapon firing this projectile counts a target as out of reach when the straight line from the
		// firer's muzzle to it dips below the ground.
		bool IsSubjectToGround;

		// With SubjectToTrenches=no, every shot at a structure with UC.PassThrough above 0 passes through to an occupant (Ares).
		bool IsSubjectToTrenches;

		// SubjectToBuildings (Ares): a building with a nonzero SolidHeight stops this projectile in flight.
		bool IsSubjectToBuildings;

		/*
		 * If this homing projectile cruises at extra altitude, then this flag will be true. It
		 * holds ten terrain levels of clearance instead of five and does not begin its dive
		 * until within six cells of the target, so it clears tall hills on the way in.
		 */
		bool IsVeryHigh;

		/*
		 * If this homing projectile flies level, then this flag will be true. While it has a target,
		 * it skips the climb over terrain and the pitch turns, so its pitch does not change.
		 */
		bool IsLevel;

		/*
		**	Does this bullet need a shadow drawn under it?  Shadowed bullets
		**	use the Height value to offset their Y position.
		*/
		bool IsShadow;

		/*
		**	If this projectile is one that ballistically arcs from ground level, up into the air and
		**	then back to the ground, where it explodes. Typical uses of this are for grenades and
		**	artillery shells.
		*/
		bool IsArcing;

		/*
		**	Certain projectiles do not travel horizontally, but rather, vertically -- they drop
		**	from a height. Bombs fall into this category and will have this value set to
		**	true. Dropping projectiles do not calculate collision with terrain (such as walls).
		*/
		bool IsDropping;

		/*
		**	Is this projectile invisible?  Some bullets and weapon effects are not directly
		**	rendered. Small caliber bullets and flame thrower flames are treated like
		**	normal projectiles for damage purposes, but are displayed using custom
		**	rules.
		*/
		bool IsInvisible;

		/*
		**	Does this bullet explode when near the target?  Some bullets only explode if
		**	it actually hits the target. Some explode even if nearby.
		*/
		bool IsProximityArmed;

		/*
		**	Does this projectile check its fuse every frame, as a steered one does? This is the
		**	Ranged key. Flak shells use it, as well as rockets.
		*/
		bool IsFueled;

		/*
		**	Is this projectile without different facing visuals?  Most plain bullets do not change
		**	visual imagery if their facing changes. Rockets, on the other hand, are equipped with
		**	the full 32 facing imagery.
		*/
		bool IsFaceless;

		/*
		**	If this is a typically inaccurate projectile, then this flag will be true. Artillery
		**	is a prime example of this type.
		*/
		bool IsInaccurate;

		/*
		**	If this bullet scatters its shots, as flak does, then this flag will be true. The aim point
		**	of an invisible bullet, and the aim of an arcing bullet, moves by a random amount that
		**	grows with the distance to the target (gamemd BulletClass::MoveTo and TechnoClass::Fire).
		*/
		bool FlakScatter;

		/*
		**	If this bullet can be fired on aircraft, then this flag will be true.
		*/
		bool IsAntiAircraft;

		/*
		**	If this bullet can fire upon ground targets, then this flag will be true.
		*/
		bool IsAntiGround;

		/*
		**	If this bullet should lose strength as it travels toward the target, then
		**	this flag will be true.
		*/
		bool IsDegenerate;

		/*
		 * If this ballistic projectile rebounds off the ground rather than detonating there,
		 * then this flag will be true. It explodes on striking a unit or after three bounces.
		 */
		bool IsBouncy;

		/*
		 * If this projectile's imagery is drawn with the animation palette rather than the
		 * normal one, then this flag will be true. Only the body is remapped, not the shadow.
		 */
		bool IsAnimPalette;

		/*
		 * If this projectile breaks up into smaller projectiles when it detonates, then this
		 * flag will be true. Rather than repeat its own warhead it fires Cluster bomblets of
		 * the AirburstWeapon straight down onto targets near the point of impact.
		 */
		bool IsSplits;

		// AirburstSpread (Ares): an Airburst projectile that sets it, and does not set Splits=yes, fires its AirburstWeapon
		// once at every cell within this many cells (in leptons here) of the burst, in place of the splitting. -1 when not set.
		int AirburstSpread;

		// AroundTarget (Ares): do the bomblets of a splitting or spreading projectile look for targets around its original target
		// rather than around the point it burst at? -1 follows Splits.
		int AroundTarget;

		// BallisticScatter.Min and BallisticScatter.Max (Ares): the range of the scatter of an inaccurate arcing shell, in
		// leptons. -1 when not set, which leaves the global [CombatDamage] BallisticScatter in charge.
		int BallisticScatterMin;
		int BallisticScatterMax;

		// Trajectory and its keys (Phobos); none for the game's own ways to fly.
		std::optional<TrajectoryRules> Trajectory;

		// Gravity (Phobos); none for the [General] Gravity.
		std::optional<double> Gravity;

		// The other keys Phobos adds.
		ProjectileKeys Keys;

		// What gravity takes off the projectile's climb each frame. A Floater feels half of it.
		double Pull(void) const;

		// The first cell on the line that SubjectToLand or SubjectToWater stops the projectile at, or null. A weapon that
		// looks for a target also counts the last cell.
		CellClass * Terrain_Obstacle(Coord const & source, Coord const & target, bool is_targeting) const;

		// An Airburst projectile detonates once whatever its Cluster is, and then fires its AirburstWeapon after the blast.
		bool Detonates_Once(void) const {return(IsSplits || IsAirburst);}

		// An Airburst projectile that does not split fires its AirburstWeapon at the nine cells around the burst.
		bool Bursts_Over_Cells(void) const {return(IsAirburst && !IsSplits);}

		/*
		 * If this bullet may only be fired upon vehicles, then this flag will be true. It
		 * overrides the IsAntiAircraft and IsAntiGround flags when threats are evaluated.
		 */
		bool IsAntiVehicle;

		/*
		 * This is the number of separate detonations this projectile produces. An ordinary
		 * projectile applies its warhead this many times, putting each later blast a random
		 * distance between ClusterScatterMin and ClusterScatterMax from the first. A splitting
		 * projectile instead releases this many bomblets.
		 */
		int Cluster;
		// ClusterScatter.Min and ClusterScatter.Max (Phobos), in leptons: 1 and 2 cells unless set.
		int ClusterScatterMin;
		int ClusterScatterMax;

		// LaserTrail.Types (Phobos): the numbers of the laser trail types the projectile draws, from its art.
		std::vector<int> LaserTrailTypes;

		// Interceptable (Phobos): 1 or 0 when set, -1 for [CombatDamage] ProjectileInterceptable. An interceptor hit
		// takes Strength down only when the projectile sets Armor (IsInterceptArmored).
		int Interceptable;
		bool IsInterceptableDeleteOnIntercept;
		WeaponTypeClass * InterceptableWeaponOverride;
		bool IsInterceptArmored;
		bool Is_Interceptable(void) const;

		/*
		 * This is the weapon supplying the bomblets that a splitting projectile releases. Each
		 * bomblet carries that weapon's projectile, damage, warhead and range, not this one's.
		 */
		WeaponTypeClass *AirburstWeapon;

		// The weapon a projectile of this type fires from where it hits at up to ShrapnelCount nearby enemies.
		WeaponTypeClass *ShrapnelWeapon;
		int ShrapnelCount;
		// Shrapnel.AffectsGround and Shrapnel.AffectsBuildings (Phobos): 1 or 0 as the type says, or -1 for the
		// [CombatDamage] value. They let the ShrapnelWeapon go off on a cell with no object, or on a structure.
		int ShrapnelAffectsGround;
		int ShrapnelAffectsBuildings;

		/*
		 * This is the fraction of its speed that a bouncy projectile keeps when it rebounds
		 * off the slope it landed on. The rebound is figured in the slope's own frame of
		 * reference, so a projectile that lands on a ramp is thrown off downhill.
		 */
		double Elasticity;

		/*
		 * This is the rate at which a homing projectile gains speed toward its maximum,
		 * expressed in leptons per game frame. While it is still launching it gains one on
		 * alternate frames instead, so that it eases away from the launcher.
		 */
		int Acceleration;

		// A homing projectile keeps flying straight out of its launcher for this many frames. With 0 it flies straight until it
		// reaches cruise speed (BulletTypeClass::CourseLockDuration).
		int CourseLockDuration;

		/*
		 * A vertical projectile flies in a straight line with no gravity, speeding up by
		 * Acceleration each frame until it reaches its weapon's speed. It detonates on
		 * meeting the ground or on climbing above DetonationAltitude leptons, which is how
		 * the nuclear missile leaves the top of the screen.
		 */
		bool IsVertical;
		int DetonationAltitude;

		/*
		 * This is the color scheme index that a voxel projectile is remapped to when it is
		 * blitted to the screen. Projectiles drawn as shapes are not affected by this.
		 */
		int Color;

		/*
		 * This is the animation that trails behind this projectile in flight -- a missile's
		 * smoke trail. It is spawned on every game frame that is a multiple of the trail delay
		 * below. If NULL, there is no trail.
		 */
		AnimTypeClass *Trailer;

		// The animation type of the projectile's image, which holds the image's CustomPalette (Ares), or NULL when no
		// animation has that name. It is looked up on the first call and kept.
		AnimTypeClass const * Image_Anim(void) const;

		// AttachedSystem (Ares): a smoke particle system that trails each projectile of this type in flight.
		ParticleSystemTypeClass const * AttachedSystem;

		// The trail delay, in frames, from the art section's SpawnDelay.
		int SpawnDelay;

		// The trail delay that replaces SpawnDelay while it is not zero. Firing a Scalable projectile sets it.
		int ScaledSpawnDelay;

		// A vehicle that fires a Scalable=yes projectile lengthens the trail delay of its type while many of these projectiles are in flight.
		bool IsScalable;

		// A FirersPalette=yes shape projectile is drawn in the color scheme of the house that fired it.
		bool IsFirersPalette;

		/*
		**	This is the rotation speed of the bullet. It only has practical value
		**	for those projectiles that performing homing action during flight -- such
		**	as with rockets. If the ROT is zero, then no homing is performed. Otherwise
		**	the projectile is considered to be a homing type.
		*/
		int ROT;

		/*
		 * This is the chance (0.0 - 1.0) that a bomblet released by a splitting projectile
		 * keeps the carrier's own target. Otherwise it picks at random from the objects
		 * standing near the point of impact, which spreads the cluster over the group.
		 */
		float RetargetAccuracy;

		// RetargetSelf and RetargetSelf.Probability (Phobos): whether a bomblet can pick the carrier's firer, and the
		// chance that it keeps the firer once picked instead of picking again.
		bool IsRetargetSelf = true;
		double RetargetSelfProbability = 0.5;

		// The Splits.* keys (Phobos): how far from the search point, in leptons, a bomblet's object target may be, whether
		// height counts, how many cells around it a cell target may be (none below 0), whether objects may be picked again,
		// and whether the AirburstWeapon's own targeting decides. A tri-state is 1 or 0 when set, -1 for [CombatDamage].
		int SplitsTargetingDistance = 1280;
		int SplitsTargetingDistanceCylindrical = -1;
		int SplitsTargetCellRange = 3;
		int SplitsAllowRepeatTargets = -1;
		int SplitsUseWeaponTargeting = -1;

		// The Airburst.* and AirburstWeapon.* keys (Phobos): only Cluster of the cells, picked at random or evenly; bomblets
		// that start at their target, at the projectile's height with SkipHeight; the firer's firepower on their damage; and a
		// scatter of their start, in leptons. A tri-state is 1 or 0 when set, -1 for [CombatDamage].
		int AirburstUseCluster = -1;
		bool IsAirburstRandomClusters = false;
		bool IsAirburstTargetAsSource = false;
		int AirburstTargetAsSourceSkipHeight = -1;
		int AirburstWeaponApplyFirepowerMult = -1;
		int AirburstWeaponSourceScatterMin = 0;
		int AirburstWeaponSourceScatterMax = 0;

		/*
		**	Some projectiles have a built in arming distance that must elapse before the
		**	projectile may explode. If this value is non-zero, then this override is
		**	applied.
		*/
		int Arming;

		/*
		 * These control the looping animation this projectile's shape plays in flight -- the
		 * first and last frame of the loop, and how many game frames each is held for. If both
		 * frame numbers are zero, the shape is taken from the projectile's facing instead.
		 */
		unsigned char AnimLow;
		unsigned char AnimHigh;
		unsigned char AnimRate;

		// AnimLength (Ares): the frames of animation each facing of a Rotates=yes projectile has; 1 is a still shape per facing.
		int AnimLength;

		/*
		**	If this bullet is of the tumbling type, then this is the modulo to factor
		**	into the game frame when determining what shape number to use for the
		**	imagery.
		*/
		int Tumble = 0;

		//---------------------------------------------------------------------
		BulletTypeClass(char const * name = NULL);
		virtual ~BulletTypeClass(void) override;

		virtual ClassID Class_ID(void) const override;

		virtual void Serialize(SaveStreamClass & stream) override;
		virtual void Post_Load(void) override;

		virtual void Detach(AbstractClass const * target, bool all = true) override;

		virtual RTTIType Fetch_RTTI(void) const override;

		virtual void Compute_CRC(CRCEngine & crc) const override;

		static BulletTypeClass *Find_Or_Make(const char * name);

		static BulletType From_Name(char const * name);
		static const char * Name_From(BulletType bullet);

		static void Init(TheaterType ) {};
		static void One_Time(void) {BASECLASS::One_Time();}

		virtual bool Read_INI(CCINIClass const & ini) override;

		virtual Coord const Coord_Fixup(Coord const & coord) const override;
		virtual bool Create_And_Place(Cell const & cell, HouseClass * house) const override {return(false);};
		virtual ObjectClass * Create_One_Of(HouseClass * house) const override {return(NULL);};

	private:
		mutable AnimTypeClass const * ImageAnim;
		mutable bool IsImageAnimKnown;
};
