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

/* $Header: /CounterStrike/BULLET.H 2     3/06/97 1:46p Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : BULLET.H                                                     *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : April 23, 1994                                               *
 *                                                                                             *
 *                  Last Update : April 23, 1994   [JLB]                                       *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

#include "facing.h"
#include "fly.h"
#include "fuse.h"
#include "lasertrail.h"
#include "object.h"
#include "velocity.h"

#include "draw.hh"

#include <memory>
#include <optional>
#include <vector>


class ConvertClass;
class BulletTypeClass;
class TechnoTypeClass;
class TechnoClass;
class WeaponTypeClass;
class AnimClass;
class ParticleSystemClass;
class TrajectoryClass;
struct VoxelDataStruct;
class Matrix3D;


class BulletClass : public ObjectClass
{
		typedef ObjectClass BASECLASS;

	public:

	public:

		/*
		**	This specifies exactly what kind of bullet this is. All of the static attributes
		**	for this bullet is located in the BulletTypeClass pointed to by this variable.
		*/
		BulletTypeClass * Class;

	private:
		/*
		**	Records who sent this "present" so that an appropriate "thank you" can
		**	be returned.
		*/
		TechnoClass * Payback;

		// Where the projectile was launched, and the cell it was in on the previous frame.
		Coord SourceCoord;
		Cell LastCell;

	public:
		Coord Launch_Coord(void) const { return(SourceCoord); }

		// Empties the list of scalable projectiles without touching them, for the objects of a failed load.
		static void Forget_Scalable(void);

		/*---------------------------------------------------------------------
		**	Constructors, Destructors, and overloaded operators.
		*/
		BulletClass(void);
		virtual ~BulletClass(void) override;

		virtual ClassID Class_ID(void) const override;

		virtual void Serialize(SaveStreamClass & stream) override;

		/*---------------------------------------------------------------------
		**	Member function prototypes.
		*/
		virtual RTTIType Fetch_RTTI(void) const override;

		void Set_Bullet_Data(BulletTypeClass const *type, AbstractClass *target, TechnoClass *payback, int strength, WarheadTypeClass const *warhead, int max_speed, bool bright);
		bool Is_Forced_To_Explode(Coord & coord) const;
		bool Target_Is_Airborne(void) const;
		int Flight_Range(void) const;
		void Bullet_Explodes(bool forced);
		void Trace_Shot(Coord const & blast, ObjectClass const * target, int strength_before) const;
		virtual int Shape_Number(void) const;
		virtual LayerType In_Which_Layer(void) const override;
		virtual void Assign_Target(AbstractClass * target);
		virtual bool Unlimbo(Coord const & coord, TVelocity3D<double> const & velocity);
		virtual ObjectTypeClass const * Class_Of(void) const override;
		virtual void Detach(AbstractClass const * target, bool all = true) override;
		virtual void Draw_It(Point2D const & point, Rect const & cliprect) const override;
		ConvertClass * Body_Drawer(void) const;
		virtual bool Mark(MarkType mark=MARK_CHANGE) override;
		virtual void AI(void) override;
		virtual Cell const * Occupy_List(bool = false) const override;
		bool Is_Homing(void) const;
		void Draw_Voxel(VoxelDataStruct const & voxeldata, Matrix3D const & transform, Point2D const & drawpoint, Rect const & cliprect, int frame, ShapeFlags_Type flags, int brightness) const;
		void Detonate(Coord const & coord);
		void Detonate_Placed(Coord const & coord);
		// Bursts on every object of the map that DetonateOnAllMapObjects names instead of at the place (Phobos). Returns whether it did.
		bool Detonate_Everywhere(void);
		// Puts a firer that rode the shot down where it bursts (Phobos UnlimboDetonate).
		void Land_Firer(Coord const & coord);
		void Detonate_Extra_Warheads(Coord const & coord);
		void Detonate_Extra_Warhead(Coord const & coord, int index);
		void Detonate_Lone_Warhead(Coord const & coord, AbstractClass * target, WarheadTypeClass const * warhead, int damage, bool full, bool bright);
		void Shrapnel(void);
		void Nuke_Maker(void);
		void Direct_Rock(void);
		bool Is_Target_Refused(WarheadTypeClass const & warhead) const;
		bool Apply_Warhead_Effect(Coord const & coord, WarheadTypeClass * warhead, bool direct_rocks);
		void Web(Coord const & coord);
		void Airburst(void);
		void Split(void);
		bool Start_Nuke_Blast(void);
		bool Start_Pre_Impact_Anim(void);

		/*
		**	If this bullet is forced to be inaccurate because of some outside means. A tank
		**	firing while moving is a good example.
		*/
		bool IsInaccurate;

		// The weapon that fired this projectile, if a weapon did.
		WeaponTypeClass const * Weapon;

		/*
		 * A nuclear blast builds up under an animation before it goes off. While SpawnNextAnim is
		 * set the projectile waits for NextAnim to finish, then detonates.
		 */
		AnimClass * NextAnim;
		bool SpawnNextAnim;

		// The heap number of the superweapon that launched this projectile, or -1. Its Light.* keys light the nuclear flash.
		int NukeSuper = -1;

	private:
		// Every projectile of a Scalable=yes type that a vehicle has fired and that is still in flight.
		static DynamicVectorClass<BulletClass *> ScalableBullets;

		// The steps of AI(): one flight model each, then the outcome of the move.
		void Fly_Vertical(Coord & coord, bool & forced, ImpactType & impact);
		void Fly_Homing(Coord & coord, bool & forced, ImpactType & impact);
		void Fly_Ballistic(Coord & coord, bool & forced, bool & collided, ImpactType & impact);
		void Vanish_If_Off_Map(Coord & coord, bool & forced, ImpactType & impact) const;
		bool Burst_On_Passed_Techno(Coord & coord, bool & forced, ImpactType & impact) const;
		void Burst_If_At_Rest(bool & forced, ImpactType & impact) const;
		bool Is_Over_Target_Cell(Coord const & coord) const;
		void Resolve_Impact(Coord & coord, bool forced, bool collided, ImpactType impact);
		void Set_Off(bool forced);
		void Parachute_AI(void);
		void Fire_Return_Weapon(void);
		void Fire_Bomblet(AbstractClass * target, int number, bool is_stock);

	public:

		void Set_Payback(TechnoClass * firer) { Set_Ref(this, Payback, firer); }
		TechnoClass * Firer(void) const {return(Payback);}
		// Where the projectile started.
		Coord const & Source_Coord(void) const {return(SourceCoord);}
		// The point it was sent to.
		Coord Fuse_Coord(void) const {return(Fuse.Fuse_Target());}

		// How fast a Parachuted projectile (Phobos) sinks, in leptons a frame and below 0; none for any other.
		std::optional<int> ParachuteFall;

		// The flight of a Trajectory projectile (Phobos) since it was launched; null for any other.
		std::unique_ptr<TrajectoryClass> Trajectory;

		// Registers this Scalable projectile and lengthens its type's trail delay while many are in flight.
		void Init_Scalable(void);

		/*
		 * The index of the house whose color scheme draws this projectile when its type sets
		 * FirersPalette=yes, or -1 when no firer was known; the local player's scheme is used then.
		 */
		int FirerHouse;

		// The house credited with a blast of a projectile that has no firer, such as one an animation's Weapon makes. Not saved: that projectile detonates as it is made.
		HouseClass * CreditedHouse = NULL;

		// The projectile's Phobos laser trails. Draw-only; not saved.
		LaserTrailsClass LaserTrails;

		// Phobos interception: the techno type whose interceptor fired this projectile, or null; its InterceptStatus
		// flags; whether it bursts when shot down; and its strength against interceptors, -1 before the first hit.
		TechnoTypeClass const * InterceptorType = NULL;
		unsigned InterceptFlags = 0;
		bool IsDetonateOnIntercept = true;
		int InterceptStrength = -1;

		void Start_Intercept(TechnoClass const * firer, BulletClass * prey, WeaponTypeClass const * weapon);
		bool Intercept_AI(void);
		void Intercept_Projectiles(Coord const & coord);
		void Be_Intercepted(TechnoClass * source, BulletClass const * interceptor);
		// The house that fired the projectile: its firer's, else the house it is credited to; null for neither.
		HouseClass const * Owner_House(void) const;

	private:
		/*
		 * This is the fuse that decides when a homing projectile has arrived. It is armed
		 * with the impact point as the projectile is launched and trips once the projectile
		 * stops closing on it.
		 */
		FuseClass Fuse;

		/*
		 * If the explosion of this projectile should light up the terrain around it, then
		 * this flag will be true. It comes from the weapon that fired the projectile.
		 */
		bool IsBright;

	public:
		/*
		 * This is the distance the projectile covers each game frame. Gravity, homing and
		 * bouncing all work by adjusting it, and the direction it points is the direction
		 * the projectile is drawn facing.
		 */
		TVelocity3D<double> Velocity;

		// The center of the target when the projectile was launched (BulletClass::MoveTo, 0x468670, keeps it at +0x140).
		Coord TargetCoord;

		// Set by the shotlog autotest step: each projectile that bursts writes a SHOTTRACE line.
		static bool TraceShots;

		/// Unused
		bool field_A4;

		/*
		 * Set while a homing projectile is still in its launch phase: acceleration is
		 * ramped gently, no turning toward the target is performed and the closure
		 * stall detector is inactive. Cleared once the projectile reaches cruise
		 * speed (fast projectiles skip the launch phase entirely).
		 */
		bool IsLaunching;

		// The frames a projectile of a CourseLockDuration type has spent flying straight.
		int CourseLockCounter;

		/*
		**	This is the target of the projectile. It is especially significant for those projectiles
		**	that home in on a target.
		*/
		AbstractClass * TarCom;

		/*
		**	The speed of this projectile.
		*/
		int MaxSpeed;

		/*
		 * Warm-up counter for the closure stall detector; counts the frames that
		 * SmoothedClosure has plainly accumulated before it switches over to the
		 * moving average form.
		 */
		int ClosureSamples;

		/*
		 * Smoothed measure of how quickly a homing projectile is closing on its
		 * target (roughly the per-frame closure in leptons scaled by the warm-up
		 * length). When it decays to nearly nothing, the projectile has stalled
		 * beside its target and is forced to detonate.
		 */
		double SmoothedClosure;

		/*
		**	The warhead of this projectile.
		*/
		WarheadTypeClass * Warhead;

		/*
		 * This is the frame of the projectile's shape that is currently displayed. It cycles
		 * between the low and high animation frames of the projectile type.
		 */
		unsigned char AnimFrame;

		/*
		 * This counts down the game frames until the next animation frame is shown. When it
		 * reaches zero it is reloaded from the animation rate of the projectile type.
		 */
		unsigned char AnimRate;

		// The smoke system that the type's AttachedSystem (Ares) trails behind this projectile, once it has been launched.
		ParticleSystemClass * AttachedSystem;
};


BulletClass * Create_Bullet(BulletTypeClass const *type, AbstractClass *target, TechnoClass *payback, int strength, WarheadTypeClass const *warhead, int max_speed, bool bright);
void Detonate_Warhead_At(Coord const & coord, AbstractClass * target, WarheadTypeClass const * warhead, int damage, TechnoClass * firer, HouseClass * house, bool full, bool bright, BulletTypeClass const * projectile = NULL);
