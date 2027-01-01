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

/* $Header: /CounterStrike/BULLET.CPP 1     3/03/97 10:24a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : BULLET.CPP                                                   *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : April 23, 1994                                               *
 *                                                                                             *
 *                  Last Update : October 10, 1996 [JLB]                                       *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   BulletClass::AI -- Logic processing for bullet.                                           *
 *   BulletClass::BulletClass -- Bullet constructor.                                           *
 *   BulletClass::Bullet_Explodes -- Performs bullet explosion logic.                          *
 *   BulletClass::Detach -- Removes specified target from this bullet's targeting system.      *
 *   BulletClass::Draw_It -- Displays the bullet at location specified.                        *
 *   BulletClass::In_Which_Layer -- Fetches the layer that the bullet resides in.              *
 *   BulletClass::Init -- Clears the bullets array for scenario preparation.                   *
 *   BulletClass::Is_Forced_To_Explode -- Checks if bullet should explode NOW.                 *
 *   BulletClass::Mark -- Performs related map refreshing under bullet.                        *
 *   BulletClass::Occupy_List -- Determines the bullet occupation list.                        *
 *   BulletClass::Shape_Number -- Fetches the shape number for the bullet object.              *
 *   BulletClass::Sort_Y -- Sort coordinate for bullet rendering.                              *
 *   BulletClass::Target_Coord -- Fetches coordinate to use when firing on this object.        *
 *   BulletClass::Unlimbo -- Transitions a bullet object into the game render/logic system.    *
 *   BulletClass::delete -- Bullet memory delete.                                              *
 *   BulletClass::new -- Allocates memory for bullet object.                                   *
 *   BulletClass::~BulletClass -- Destructor for bullet objects.                               *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"
#include "ovrlight.h"

#include "autotest.h"
#include "bullet.h"
#include "goptions.h"
#include "gpudraw.h"

#include "_convert.h"
#include "_map.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "aircraft.h"
#include "anim.h"
#include "building.h"
#include "bullettype.h"
#include "ccrand.h"
#include "_rand.h"
#include "cell.h"
#include "custompalette.h"
#include "combat.h"
#include "computerai.h"
#include "crit.h"
#include "convert.h"
#include "draw.h"
#include "empulse.h"
#include "fly.h"
#include "house.h"
#include "houstype.h"
#include "infantry.h"
#include "infatype.h"
#include "inline.h"
#include "lightcon.h"
#include "lstorm.h"
#include "simmath.h"
#include "suprtype.h"
#include "map.h"
#include "missile.h"
#include "revent.h"
#include "overtype.h"
#include "partsys.h"
#include "phobosgeneral.h"
#include "phobosobject.h"
#include "phobosrules.h"
#include "phobostechno.h"
#include "playerdisplay.h"
#include "psystype.h"
#include "radsite.h"
#include "rules.h"
#include "savestream.h"
#include "scheme.h"
#include "stimer.h"
#include "sun.h"
#include "syncrechook.h"
#include "tactical.h"
#include "techno.h"
#include "tracker.h"
#include "looseshot.h"
#include "trajectory.h"
#include "unit.h"
#include "vanim.h"
#include "voxdrsys.h"
#include "projectilerules.h"
#include "warhead.h"
#include "warheadblast.h"
#include "warheadeffects.h"
#include "warheadhit.h"
#include "dbgprint.h"
#include "ebolt.h"
#include "laser.h"
#include "weapon.h"

#include <algorithm>
#include <intrin.h>




/***********************************************************************************************
 * BulletClass::BulletClass -- Bullet constructor.                                             *
 *                                                                                             *
 *    This is the constructor for the bullet class. It handles all                             *
 *    initialization of the bullet and starting it in motion toward its                        *
 *    target.                                                                                  *
 *                                                                                             *
 * INPUT:   id       -- The type of bullet this is (could be missile).                         *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/02/1994 JLB : Created.                                                                 *
 *   06/20/1994 JLB : Firer is a base class pointer.                                           *
 *   12/10/1994 JLB : Auto calculate range optional.                                           *
 *   12/12/1994 JLB : Handles small arms as an instantaneous effect.                           *
 *   12/23/1994 JLB : Fixed scatter algorithm for non-homing projectiles.                      *
 *   12/31/1994 JLB : Removed range parameter (not needed).                                    *
 *=============================================================================================*/
BulletClass::BulletClass(void) :
	BASECLASS(),
	Class(NULL),
	Payback(NULL),
	SourceCoord(COORD_NONE),
	LastCell(CELL_NONE),
	Weapon(NULL),
	NextAnim(NULL),
	SpawnNextAnim(false),
	FirerHouse(-1),
	IsInaccurate(false),
	Fuse(),
	IsBright(false),
	SmoothedClosure(0),
	field_A4(true),
	IsLaunching(true),
	CourseLockCounter(0),
	TargetCoord(COORD_NONE),
	TarCom(NULL),
	MaxSpeed(0),
	ClosureSamples(0),
	Warhead(NULL),
	AnimFrame(0),
	AnimRate(0),
	AttachedSystem(NULL)
{
	Create_ID();
	Bullets.Add(this);
	Track_Anim_Holder(this);
}


/// <summary>
/// Fills in the firing data for a newly created projectile.
/// This routine is used by Create_Bullet to tell the projectile everything it must know
/// about the shot -- what it is, what it was aimed at, and who is to be credited for the
/// damage it causes.
/// </summary>
/// <param name="payback">The object that fired the shot. It receives credit for any kill.</param>
/// <param name="strength">The damage the projectile will inflict when it detonates.</param>
/// <param name="bright">Should the impact throw off a lighting flash?</param>
void BulletClass::Set_Bullet_Data(BulletTypeClass const *type, AbstractClass *target, TechnoClass *payback, int strength, WarheadTypeClass const *warhead, int max_speed, bool bright)
{
	Class = (BulletTypeClass *)type;
	Set_Ref(this, Payback, payback);
	Set_Ref(this, TarCom, target);
	MaxSpeed = max_speed;
	Warhead = (WarheadTypeClass *)warhead;
	IsBright = bright;
	Strength = strength;
	AnimFrame = 0;
	AnimRate = Class->AnimRate;
	FirerHouse = (Class->IsFirersPalette && payback != NULL && payback->House != NULL) ? (int)payback->House->HeapID : -1;
}


DynamicVectorClass<BulletClass *> BulletClass::ScalableBullets;
bool BulletClass::TraceShots = false;


void BulletClass::Forget_Scalable(void)
{
	ScalableBullets.Clear();
}


/// <summary>
/// Counts this projectile among the Scalable projectiles in flight and sets its type's trail delay
/// to the type's SpawnDelay plus one frame for every three projectiles beyond five
/// (BulletClass::InitScalable, 0x46B280). Callers pass only projectiles of a Scalable=yes type.
/// </summary>
void BulletClass::Init_Scalable(void)
{
	ScalableBullets.Add(this);
	Class->ScaledSpawnDelay = Class->SpawnDelay + std::max(ScalableBullets.Count() - 5, 0) / 3;
}


/***********************************************************************************************
 * BulletClass::~BulletClass -- Destructor for bullet objects.                                 *
 *                                                                                             *
 *    The bullet destructor must detect if a dog has been attached to this bullet. If so,      *
 *    then the attached dog must be unlimboed back onto the map. This operation is necessary   *
 *    because, unlike other objects, the dog flies with the bullet it fires.                   *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/06/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
BulletClass::~BulletClass(void)
{
	ScalableBullets.Delete(this);
	Untrack_Anim_Holder(this);
	Detach_This_From_All(this, true);

	if (GameActive) {
#if NEVER
		/*
		**	SPECIAL CASE:
		**	The dog is attached to the dog bullet in a limbo state. When the bullet is
		**	destroyed, the dog must come back out of limbo at the closest location possible to
		**	the bullet.
		*/
		if (Payback != NULL && Payback->What_Am_I() == RTTI_INFANTRY && ((InfantryClass *)Payback)->Class->IsDog) {

			InfantryClass * dog = (InfantryClass *)Payback;
			if (dog) {
				bool unlimbo = false;
				Dir256 dogface = dog->PrimaryFacing;
				COORDINATE newcoord = Coord;

				/*
				**	Ensure that the coordinate, that the dog is to appear at, is legal. If not,
				**	then find a nearby legal location.
				*/
				if (Can_Enter_Cell(newcoord) != MOVE_OK) {
					newcoord = Map.Nearby_Location(newcoord.As_Cell(), dog->Class->Speed);
				}

				/*
				**	Try to put the dog down where the target impacted.  If we can't
				**	put it in that cell, then scan through the adjacent cells,
				**	starting with our current heading, until we find a place where
				**	we can put him down.  If all 8 adjacent cell checks fail, then
				**	just delete the dog.
				*/
				for (int i = FACING_NONE; i < FACING_COUNT; i++) {
					if (i != FACING_NONE) {
						newcoord = Adjacent_Cell(Coord, FacingType(i));
					}
					{
						ScenarioInitScope const scope;
						if (dog->Unlimbo(newcoord, dog->PrimaryFacing)) {
							dog->Mark(MARK_DOWN);
							dog->Do_Action(DO_DOG_MAUL, true);
							if (dog->WasSelected) {
								dog->Select();
							}
							unlimbo = true;
							break;
						}
					}
				}

				Set_Ref(this, Payback, 0);

				if (!unlimbo) {
					delete dog;
				}
			}
		}
	#endif
		BulletClass::Limbo();
	}

	Class=0;
	Set_Ref(this, Payback, 0);
	Bullets.Delete(this);
}


/***********************************************************************************************
 * BulletClass::Occupy_List -- Determines the bullet occupation list.                          *
 *                                                                                             *
 *    This function will determine the cell occupation list and return a pointer to it. Most   *
 *    bullets are small and the list is usually short, but on occasion, it can be a list that  *
 *    rivals the size of regular vehicles.                                                     *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to the cell offset list that covers all the cells a bullet  *
 *          is over.                                                                           *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/20/1994 JLB : Created.                                                                 *
 *   01/05/1995 JLB : Handles projectiles with altitude.                                       *
 *=============================================================================================*/
Cell const * BulletClass::Occupy_List(bool) const
{
	static Cell const _list[] = { REFRESH_EOL };

	return(_list);
}


/***********************************************************************************************
 * BulletClass::Mark -- Performs related map refreshing under bullet.                          *
 *                                                                                             *
 *    This routine marks the objects under the bullet so that they will                        *
 *    be redrawn. This is necessary as the bullet moves -- objects under                       *
 *    its path need to be restored.                                                            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/02/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool BulletClass::Mark(MarkType mark)
{
	if (BASECLASS::Mark(mark)) {
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * BulletClass::AI -- Logic processing for bullet.                                             *
 *                                                                                             *
 *    This routine will perform all logic (flight) logic on the bullet.                        *
 *    Primarily this is motion, fuse tracking, and detonation logic. Call                      *
 *    this routine no more than once per bullet per game tick.                                 *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/02/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void BulletClass::AI(void)
{
	Coord	coord;

	BASECLASS::AI();

	if (!IsActive) return;

	if (Intercept_AI()) {
		return;
	}

	/*
	 * A nuclear blast waits here while its build-up animation plays, and goes off when that
	 * animation ends (BulletClass::Update, 0x4666E0).
	 */
	if (SpawnNextAnim) {
		bool const follows = Warhead != NULL && Warhead->IsPreImpactAnimMoves;
		if (NextAnim != NULL) {
			// A PreImpactAnim.Moves warhead's projectile keeps to the animation, to go off where it ends (Ares).
			if (follows) {
				PositionCoord = NextAnim->PositionCoord;
			}
			return;
		}
		SpawnNextAnim = false;
		if (follows) {
			Set_Ref(this, TarCom, &Map[PositionCoord]);
		}
		Bullet_Explodes(false);
		Delete_Me();
		return;
	}

	if (Trajectory != nullptr && Trajectory->AI()) {
		Set_Off(false);
		return;
	}

	if (ParachuteFall) {
		Parachute_AI();
	}

	/*
	**	Ballistic objects are handled here.
	*/
	bool collided = false;
	bool forced = false;			// Forced explosion.

	/*
	 * A dropping projectile that has finished its fall has arrived and must
	 * detonate.
	 */
	if (Class->IsDropping && !IsFalling) {
		forced = true;
	}

	/*
	 * Projectiles that carry an animation cycle through their frames here,
	 * looping back to the start of the sequence when the end is passed.
	 */
	if (Class->AnimLow || Class->AnimHigh) {
		AnimRate--;
		if (AnimRate == 0) {
			AnimRate = Class->AnimRate;
			AnimFrame++;
			if (AnimFrame > Class->AnimHigh) {
				AnimFrame = Class->AnimLow;
			}
		}
	}

	/*
	**	Move the projectile forward according to its speed
	**	and direction.
	*/
	coord = PositionCoord;

	/*
	 * Projectiles that leave a trail behind them drop one puff of it on every
	 * frame that is a multiple of their type's SpawnDelay.
	 */
	if (Class->Trailer != NULL) {
		int const delay = Class->ScaledSpawnDelay != 0 ? Class->ScaledSpawnDelay : Class->SpawnDelay;
		if (delay > 0 && !(Frame % delay)) {
			AnimClass * const puff = new AnimClass(Class->Trailer, coord, 1, 1);
			puff->Set_Invoker(Payback, CreditedHouse);
		}
	}

	ImpactType impact = IMPACT_NONE;

	/*
	 * There are three flight models. A vertical projectile flies straight along
	 * its velocity. A projectile that has a rate of turn is flown by the missile
	 * autopilot, which steers it toward its target and over any terrain in the
	 * way. Everything else merely follows the arc it was launched along and
	 * bounces off whatever it lands on.
	 */
	if (Class->IsVertical) {
		Fly_Vertical(coord, forced, impact);
	} else if (Class->ROT > 0) {
		Fly_Homing(coord, forced, impact);
	} else {
		Fly_Ballistic(coord, forced, collided, impact);
	}

	LaserTrails.Update_Projectile(Class->LaserTrailTypes, PositionCoord, coord, Payback != NULL ? Payback->House : CreditedHouse);
	Resolve_Impact(coord, forced, collided, impact);
}


// Sends a projectile that has left the map back to its last position and ends its flight.
void BulletClass::Vanish_If_Off_Map(Coord & coord, bool & forced, ImpactType & impact) const
{
	if (!Map.In_Radar(coord)) {
		coord = PositionCoord;
		forced = true;
		impact = IMPACT_EDGE;
	}
}


/// <summary>
/// A projectile without a rate of turn that passes within half a cell of somebody bursts, on that object unless the
/// projectile is Inaccurate. The firer and its allies are ignored (BulletClass::Update, 0x4678F8 to 0x467A10).
/// </summary>
/// <returns>bool; Did it burst? The checks that follow in the original are then skipped.</returns>
bool BulletClass::Burst_On_Passed_Techno(Coord & coord, bool & forced, ImpactType & impact) const
{
	TechnoClass const * techno = Map[coord].Cell_Techno();
	if (techno == NULL || techno == Payback || (Payback != NULL && Payback->House->Is_Ally(techno))) {
		return(false);
	}
	if (coord.Gamemd_Distance_To(techno->PositionCoord) >= CELL_LEPTON / 2) {
		return(false);
	}
	forced = true;
	impact = IMPACT_NORMAL;
	if (!Class->IsInaccurate) {
		coord = techno->PositionCoord;
	}
	return(true);
}


/// <summary>
/// A projectile without a rate of turn that barely moves close to the ground has finished its flight. An invisible
/// Vertical one, which stands still at its target from the start, goes off this way (BulletClass::Update, 0x467B1A).
/// </summary>
void BulletClass::Burst_If_At_Rest(bool & forced, ImpactType & impact) const
{
	if (Velocity.Speed() < 10 && HeightAGL < 10) {
		forced = true;
		impact = IMPACT_NORMAL;
	}
}


void BulletClass::Fly_Vertical(Coord & coord, bool & forced, ImpactType & impact)
{
	/*
	 * A vertical projectile speeds up toward its weapon's speed and flies straight,
	 * with no gravity and no steering (the Vertical branch of BulletClass::AI, 0x4666E0).
	 */
	double speed = Velocity.Speed();
	if ((int)speed < MaxSpeed) {
		if (Velocity.X == 0 && Velocity.Y == 0 && Velocity.Z == 0) {
			Velocity = TVelocity3D<double>(100.0, 0.0, 0.0);
		}
		Velocity.Set_Speed((int)speed + Class->Acceleration);
	}

	Coord old_coord = coord;
	coord.X += (int)Velocity.X;
	coord.Y += (int)Velocity.Y;
	coord.Z += (int)Velocity.Z;

	if (coord.Z > Class->DetonationAltitude || coord.Z < Map.Get_Height_GL(coord)) {
		forced = true;
		impact = IMPACT_NORMAL;
	} else if (Map[coord].IsUnderBridge || Map[old_coord].IsUnderBridge) {
		int bridge_height = Map.Get_Height_GL(coord) + BRIDGE_LEPTON_HEIGHT;
		if (coord.Z < bridge_height && old_coord.Z >= bridge_height || coord.Z >= bridge_height && old_coord.Z < bridge_height) {
			forced = true;
			impact = IMPACT_NORMAL;
		}
	}
	if (Burst_On_Passed_Techno(coord, forced, impact)) {
		return;
	}
	Vanish_If_Off_Map(coord, forced, impact);
	Burst_If_At_Rest(forced, impact);
}


void BulletClass::Fly_Homing(Coord & coord, bool & forced, ImpactType & impact)
{
	/*
	 * This is how many frames the closure detector spends warming up, and also
	 * the closure value beneath which a homing projectile is judged to have
	 * stopped gaining on its target.
	 */
	static const int _limit = 4 * TICKS_PER_SECOND;

	double speed = Velocity.Speed();
	int max_speed = MaxSpeed;

	/*
	 * The projectile stays in its launch phase until it has worked up to
	 * cruising speed. A fast projectile is given no launch phase at all.
	 * A type with CourseLockDuration instead stays in it for that many frames
	 * (BulletClass::Update, 0x4666E0).
	 */
	if (Class->CourseLockDuration == 0) {
		if (MaxSpeed >= 40 || speed + 0.5 >= max_speed) {
			IsLaunching = false;
		}
	} else if (CourseLockCounter < Class->CourseLockDuration) {
		CourseLockCounter++;
		if (CourseLockCounter >= Class->CourseLockDuration) {
			IsLaunching = false;
		}
	}

	int acceleration = Class->Acceleration;

	/*
	**	Homing projectiles constantly change facing to face toward the target but
	**	they only do so every other game frame (improves game speed and makes
	**	missiles not so deadly).
	*/
	if (IsLaunching && Class->CourseLockDuration == 0) {
		acceleration = (Frame % 2 == 0) ? 1 : 0;
	}

	/*
	 * Work the projectile's speed toward its maximum, accelerating while it
	 * is flying too slowly and coasting down while it is flying too fast.
	 */
	if (speed < max_speed) {
		speed += acceleration;
		if (speed >= max_speed) {
			speed = max_speed;
		}
		Velocity.Set_Speed(speed);
	} else if (speed > max_speed) {
		speed -= acceleration / 2;
		if (speed <= 0) {
			speed = 0;
		}
		Velocity.Set_Speed(speed);
	}

	TVelocity3D<double> velocity = Velocity;

	/*
	 * Fetch the point to home on. An object is aimed at through its target
	 * coordinate so that the projectile strikes the body of the victim
	 * rather than the ground it happens to be standing on.
	 */
	Coord target_coord = TarCom != NULL ? Aim_Coord(*TarCom) : COORD_NONE;
	if (Class->Keys.MissileKeepTargetCoord.value_or(Rule->ProjectileDefault.IsMissileKeepTargetCoord)) {
		if (TarCom != NULL) {
			TargetCoord = target_coord;
		} else {
			target_coord = TargetCoord;
		}
	}

	/*
	 * Swing the rate of turn above and below its nominal value over a
	 * fifteen frame cycle. This is what gives a missile its weaving flight
	 * path. The projectile's ID is mixed into the cycle so that missiles
	 * fired together do not all weave in unison.
	 */
	double & rotvar = Rule->MissileROTVar;
	double phase = ((Frame + Fetch_ID()) % TICKS_PER_SECOND) * (1.0 / TICKS_PER_SECOND);
	int rot = (Sim_Sin(phase * DEG_TO_RAD(360)) * rotvar + (rotvar + 1)) * Class->ROT;

	/*
	 * Allow a sharper turn over the last cell of the approach so that the
	 * projectile can still catch a target that dodges at the last moment.
	 */
	if (Center_Coord().Gamemd_Distance_To(target_coord) < CELL_LEPTON) {
		rot *= 1.5;
	}

	Coord old_coord = coord;

	/*
	 * A projectile chasing an aircraft flies straight at its quarry rather
	 * than hugging the terrain on the way, since there is no ground between
	 * the two of them that needs clearing. A flying vehicle or soldier does
	 * not count (BulletClass::Update, 0x466CD6).
	 */
	bool const is_aircraft = TarCom != NULL && TarCom->RTTI == RTTI_AIRCRAFT;

	int distance = Projectile_Motion(coord, velocity, target_coord, DirType((Dir256)(IsLaunching == false ? rot : 0)), is_aircraft, Class->IsAirburst, Class->IsVeryHigh, Class->IsLevel);
	CellClass * cellptr = &Map[coord];
	TVelocity3D<double> new_velocity = velocity;
	Velocity = new_velocity;

	/*
	 * The projectile has arrived once it is within half a frame's travel of
	 * its target or it has flown into the ground. One that arrives while
	 * still airborne is snapped onto the target first so that the explosion
	 * is seen on the victim. An airburst projectile is left where it is,
	 * since it is meant to go off overhead.
	 */
	double half_speed = Velocity.Speed() * 0.5;
	if (distance <= half_speed || HeightAGL <= 0) {
		forced = true;
		impact = IMPACT_NORMAL;
		if (HeightAGL > 0 && !Class->IsAirburst && target_coord != COORD_NONE) {
			coord = target_coord;
		}
	}

	/*
	 * A projectile whose target is gone detonates once it has climbed MissileSafetyAltitude
	 * above the ground (the homing branch of BulletClass::AI, 0x4666E0).
	 */
	if (target_coord == COORD_NONE && HeightAGL >= Class->Keys.MissileSafetyAltitude.value_or(Rule->MissileSafetyAltitude)) {
		forced = true;
		impact = IMPACT_NORMAL;
	}

	/*
	 * Keep a smoothed measure of how quickly the projectile is gaining on
	 * its target. The first sixty frames are merely accumulated; after that
	 * the measure decays toward the closure of the moment. Should it fall
	 * away to nearly nothing, then the projectile is circling its target
	 * instead of closing on it and is forced to detonate rather than fly
	 * forever. Airburst and very high projectiles are exempt, since they
	 * come down on their targets from above.
	 */
	int delta = Gamemd_Distance(old_coord, target_coord) - Gamemd_Distance(coord, target_coord);

	if (!IsLaunching) {
		if (ClosureSamples < _limit) {
			ClosureSamples++;
			SmoothedClosure += delta;
		} else {
			SmoothedClosure = SmoothedClosure * ((4 * TICKS_PER_SECOND - 1.0) / (4 * TICKS_PER_SECOND)) + delta;
			if (SmoothedClosure >= 0 && SmoothedClosure < _limit) {
				if (!Class->IsAirburst && !Class->IsVeryHigh) {
					forced = true;
					impact = IMPACT_NORMAL;
				}
			}
		}
	}

	/*
	 * A projectile that crossed the plane of a bridge deck during this step,
	 * from either side, strikes the bridge instead of passing through it.
	 */
	if (impact == IMPACT_NONE && (cellptr->IsUnderBridge || Map[old_coord].IsUnderBridge)) {
		int bridge_height = Map.Get_Height_GL(coord) + BRIDGE_LEPTON_HEIGHT;
		if (coord.Z > bridge_height && old_coord.Z < bridge_height || coord.Z < bridge_height && old_coord.Z > bridge_height) {
			impact = IMPACT_NORMAL;
			coord.Z = bridge_height;
			forced = true;
		}
	}
}


void BulletClass::Fly_Ballistic(Coord & coord, bool & forced, bool & collided, ImpactType & impact)
{
	/*
	 * The position local briefly holds the current velocity: it seeds the
	 * two velocity locals and the slow-speed check before being reused as
	 * the floating point position for the flight step below.
	 */
	TVelocity3D<double> position = Velocity;
	TVelocity3D<double> new_velocity = position;
	TVelocity3D<double> velocity(position.X, position.Y, position.Z);

	/*
	 * A projectile that is barely moving at all has nothing left to do but
	 * land.
	 */
	if (position.Speed() < 8) {
		impact = IMPACT_NORMAL;
	}
	position.X = coord.X;
	position.Y = coord.Y;
	position.Z = coord.Z;

	/*
	 * Floating projectiles fall at half gravity, which is what gives them
	 * their lazy drifting arc. A trajectory (Phobos) moves its projectile by
	 * the velocity alone.
	 */
	double const gravity = Trajectory != nullptr ? 0.0 : Class->Pull();

	TechnoClass * payback = Payback;
	double elasticity = Class->Elasticity;

	/*
	 * Pull the projectile down by gravity and then step it forward along
	 * its arc.
	 */
	velocity.Z -= gravity;

	Coord old_coord(position.X, position.Y, position.Z);
	position += velocity;

	Coord new_coord(position.X, position.Y, position.Z);
	int height = Map.Get_Height_GL(new_coord);
	int bridge_height = height + BRIDGE_LEPTON_HEIGHT;

	CellClass * cellptr = &Map[new_coord];

	/*
	 * See if the arc carried the projectile through the deck of a bridge,
	 * either dropping onto it from above or rising into it from below.
	 */
	bool const skips_bridges = Trajectory != nullptr && Trajectory->Skips_Bridges();
	BridgeDeckCrossing crossing = Map.Cross_Bridge_Deck(old_coord, new_coord, bridge_height);
	bool fell_through_bridge = !skips_bridges && (crossing == DECK_CROSSING_FELL_ONTO);
	bool rose_through_bridge = !skips_bridges && (crossing == DECK_CROSSING_ROSE_INTO);

	/*
	 * Otherwise see if the projectile ran into a wall or a building on the
	 * way. The firer's own building, a dormant laser fence, a one-cell building
	 * that undeploys into a vehicle (BuildingClass::IsStrange, 0x457620), and
	 * anything belonging to an ally are all passed through harmlessly.
	 */
	bool hit_obstacle = false;
	if (!fell_through_bridge && !rose_through_bridge) {
		if (position.Z >= height && position.Z - 150 < height) {
			BuildingClass * building = cellptr->Cell_Building();
			if (building != NULL || cellptr->Has_Wall_Or_Gate()) {
				hit_obstacle = true;
				if (building != NULL) {
					if (building == payback || building->Class->IsLaserFence && building->LaserFenceFrame >= 8) {
						hit_obstacle = false;
					}
					if (building->Class->Is_Single_Cell_Vehicle()) {
						hit_obstacle = false;
					}
					if (payback != NULL && payback->House->Is_Ally(building)) {
						hit_obstacle = false;
					}
				}
			}
		}
	}

	/*
	 * A projectile that has gone below the ground, through a bridge deck or into an obstacle on the way
	 * stops there only when its firer is gone: it is put back on the surface, bounced off it and bursts.
	 * While the firer lives, a projectile that crosses a deck bursts on it, and one that hits the ground
	 * or an obstacle flies on below the surface (BulletClass::Update, 0x467609). Bouncy is not read.
	 */
	if (position.Z < height || fell_through_bridge || rose_through_bridge || hit_obstacle) {
		if (payback == NULL) {
			if (fell_through_bridge) {
				position.Z = bridge_height;
			} else if (rose_through_bridge) {
				position.Z = bridge_height - 20;
			} else if (height - 100 < position.Z) {
				position.Z = height;
			}

			/*
			 * The velocity is rotated into the frame of the ground slope, damped by the
			 * projectile's elasticity, reflected in Z, and rotated back out again.
			 */
			Matrix3D slope_matrix = Get_Slope_Matrix(TacticalMap->Get_Cell_Ramp(new_coord));
			Matrix3D slope_matrix_inv = Matrix3D::Orthogonal_Inverse(slope_matrix);
			Vector3 vec(velocity.X, -velocity.Y, velocity.Z);
			vec = slope_matrix_inv.Rotate_Vector(vec);
			vec *= elasticity;
			vec.Z = -vec.Z;
			vec = slope_matrix.Rotate_Vector(vec);
			velocity.X = vec.X;
			velocity.Y = -vec.Y;
			velocity.Z = vec.Z;

			impact = IMPACT_NORMAL;
			forced = true;
		} else if (fell_through_bridge || rose_through_bridge) {
			position.Z = fell_through_bridge ? bridge_height : bridge_height - 20;
			impact = IMPACT_NORMAL;
			forced = true;
		}
	}

	coord.X = (int)position.X;
	coord.Y = (int)position.Y;
	coord.Z = (int)position.Z;

	/*
	 * A projectile low over its target's cell strikes the target, whatever it struck on the way. This
	 * skips the checks below and leaves the velocity as it was (BulletClass::Update, 0x467840). A
	 * trajectory decides by itself where its projectile goes off.
	 */
	if (Trajectory == nullptr && Is_Over_Target_Cell(coord)) {
		forced = true;
		collided = true;
		impact = IMPACT_NORMAL;
		return;
	}

	if (Trajectory == nullptr && Burst_On_Passed_Techno(coord, forced, impact)) {
		return;
	}

	/*
	 * A projectile that has flown off the edge of the world is left at its
	 * last known position and vanishes.
	 */
	Vanish_If_Off_Map(coord, forced, impact);

	new_velocity.X = velocity.X;
	new_velocity.Y = velocity.Y;
	// One that hangs on a parachute gathers no speed (Phobos).
	if (!ParachuteFall) {
		Velocity = TVelocity3D<double>(new_velocity.X, new_velocity.Y, velocity.Z);
	}

	Burst_If_At_Rest(forced, impact);
}


/// <summary>
/// Is a projectile moving to coord low enough over its target to strike it? It must be within two levels of the
/// ground where it is now, and coord must lie in the cell of the target's launch-time center or in a cell of the
/// structure standing there (BulletClass::Update, 0x467840 and 0x4678C8).
/// </summary>
bool BulletClass::Is_Over_Target_Cell(Coord const & coord) const
{
	if (TargetCoord == COORD_NONE || HeightAGL >= 2 * LEVEL_LEPTON_H) {
		return(false);
	}
	if (coord.As_Cell() == TargetCoord.As_Cell()) {
		return(true);
	}
	BuildingClass const * building = Map[coord].Cell_Building();
	return(building != NULL && building == Map[TargetCoord].Cell_Building());
}


void BulletClass::Resolve_Impact(Coord & coord, bool forced, bool collided, ImpactType impact)
{
	switch (impact) {
		/*
		**	When a projectile reaches the edge of the world, it
		**	vanishes from existence -- presumed to explode off
		**	map.
		*/
		case IMPACT_EDGE:
			Mark();
			Delete_Me();
			break;

		default:
		case IMPACT_NONE:

		/*
		**	The projectile has moved. Check its fuse. If detonation
		**	is signaled, then do so. Otherwise, just move.
		*/
		case IMPACT_NORMAL: {
			Mark();

			PositionCoord = coord;

			/*
			 * A projectile that flies into an active firestorm wall is consumed
			 * by it. The wall lets its owner's own fire through, as it does any
			 * projectile built to ignore firestorms.
			 */
			BuildingClass * building = Map[coord].Cell_Building();
			if (building != NULL && building->Class->IsFirestormWall && building->House->FirestormDefenseActivated) {
				if (Payback == NULL || building->House != Payback->House) {
					if (Class_Of() != NULL && !Class_Of()->IsIgnoresFirestorm) {
						building->Crossing_Firestorm(this, false);
						Delete_Me();
						return;
					}
				}
			}

			/*
			**	See if the bullet should be forced to explode now in spite of what
			**	the fuse would otherwise indicate. Maybe the bullet hit a wall?
			*/
			if (!forced) {
				Coord cur_coord = PositionCoord;
				forced = Is_Forced_To_Explode(cur_coord);
				PositionCoord = cur_coord;
			}

			// A projectile forced to burst below the ground bursts on it (BulletClass::Update, 0x467BF0).
			if (forced && HeightAGL < 0) {
				HeightAGL = 0;
			}
			LastCell = PositionCoord.As_Cell();

			/*
			**	If the bullet is not to explode, then perform normal flight
			**	maintenance (usually nothing). Otherwise, explode and then
			**	delete the bullet.
			*/
			// Ranged=yes projectiles (IsFueled) check their fuse as homing ones do, so a flak shell bursts near its aim
			// point rather than falling to the ground (BulletClass::Update, 0x467C0C).
			FuseResultType fuse = (Is_Homing() || (Class->IsFueled && Trajectory == nullptr)) ? Fuse.Fuse_Checkup(coord) : FUSE_WAIT;

			// A far trip by a jump-jet infantry owner counts as close (BulletClass::Update, 0x467C3C).
			if (fuse == FUSE_EXPLODE_FAR) {
				InfantryClass const * jumper = dynamic_cast<InfantryClass const *>(Payback);
				if (jumper != NULL && jumper->Class->IsJumpJet) {
					fuse = FUSE_EXPLODE_CLOSE;
				}
			}

			// A Ranged=yes projectile that has flown its weapon's ProjectileRange from where it was fired runs out of fuel (Ares).
			if (fuse == FUSE_WAIT && Class->IsFueled && Weapon != NULL && SourceCoord != COORD_NONE &&
				SourceCoord.Gamemd_Distance_To(TPoint2D<int>(coord.X, coord.Y)) >= Flight_Range()) {
				fuse = FUSE_EXPLODE_FAR;
			}
			if (!forced && (Class->IsDropping || fuse == FUSE_WAIT)) {
				/*
				**	Certain projectiles lose strength when they travel.
				*/
				if (Class->IsDegenerate && Strength > 5) {
					Strength--;
				}

			} else {
				/*
				 * Nudge the detonation onto the target itself when the
				 * projectile went off close by, so that the explosion is seen
				 * to strike the victim rather than the air alongside it. A
				 * collision is judged three times as generously as a mere fuse
				 * expiry. An airburst or Inaccurate projectile is always left
				 * where it went off (BulletClass::Update, 0x467CD0 and 0x467CDE).
				 */
				if (TarCom != NULL) {
					if ((fuse == FUSE_EXPLODE_CLOSE || collided) && !Class->IsAirburst && !Class->IsInaccurate) {
						Coord midpoint = coord;
						Coord target_coord = TarCom->As_Coord();
						midpoint.Z = (midpoint.Z + target_coord.Z) / 2;
						int target_distance = midpoint.Gamemd_Distance_To(target_coord);
						if (collided) {
							target_distance /= 3;
						}

						if (fuse == FUSE_EXPLODE_CLOSE || target_distance <= std::max(CELL_LEPTON / 2.0, Velocity.Speed() * 2)) {
							PositionCoord = TarCom->Center_Coord();
						}
					}
				}
				Set_Off(forced);
			}
			break;
		}
	}
}


// A Parachuted projectile sinks at its own rate in place of the one every other object under a parachute takes (Phobos).
void BulletClass::Parachute_AI(void)
{
	*ParachuteFall = std::max(*ParachuteFall - Class->Keys.ParachutedFallRate, Class->Keys.ParachutedMaxFallRate.value_or(Rule->ParachuteMaxFallRate));
	Riser.Z = *ParachuteFall;
	AUTOTEST_LOG("parachute of %s falls %d at height %d frame %d\n", Class->Name(), *ParachuteFall, HeightAGL, (int)Frame);
}


// Ends the flight where the projectile is. Some warheads put an animation before the blast.
void BulletClass::Set_Off(bool forced)
{
	if (Trajectory != nullptr) {
		Trajectory->Prepare_Detonation();
	}
	if (stricmp(Warhead->Name(), "NUKE") == 0) {
		Submit_Radar_Event(RADAREVENT_SUPERWEAPON, Get_Coord().As_Cell());
		if (Start_Nuke_Blast()) {
			return;
		}
	} else if (Warhead->PreImpactAnim != NULL && Start_Pre_Impact_Anim()) {
		return;
	}
	Bullet_Explodes(forced);
	Delete_Me();
}


/***********************************************************************************************
 * BulletClass::Shape_Number -- Fetches the shape number for the bullet object.                *
 *                                                                                             *
 *    Use this routine to fetch a shape number to use for this bullet object.                  *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the shape number to use when drawing this bullet.                     *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/06/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
int BulletClass::Shape_Number(void) const
{
	int shapenum = 0;

	if (!Class->IsFaceless) {
		shapenum = UnitClass::BodyShape[DirType(Sim_Atan2(-Velocity.Y, Velocity.X)).As_Dir32()];
		shapenum = ProjectileRules::Rotating_Frame(shapenum, Class->AnimLength, Class->AnimRate, Frame);
	}

	if (Class->AnimLow || Class->AnimHigh) {
		shapenum = AnimFrame;
	}

	return(shapenum);
}


// The drawer of the projectile's body: its image's CustomPalette (Ares), the animation palette, the firer's colors or the
// unit palette, whichever the type asks for first. A palette file that is missing counts as none.
ConvertClass * BulletClass::Body_Drawer(void) const
{
	AnimTypeClass const * image = Class->Image_Anim();
	ConvertClass * custom = image != NULL ? Custom_Palette_Drawer(image->CustomPalette) : NULL;
	if (custom != NULL) {
		return(custom);
	}
	if (Class->IsAnimPalette) {
		return(AnimDrawer);
	}
	if (Class->IsFirersPalette) {
		HouseClass const * firer = FirerHouse >= 0 && FirerHouse < Houses.Count() ? Houses[FirerHouse] : PlayerPtr;
		if (firer != NULL) {
			return(ColorSchemes[House_Display_Scheme(firer)]->Converter);
		}
	}
	return(NormalDrawer);
}


/***********************************************************************************************
 * BulletClass::Draw_It -- Displays the bullet at location specified.                          *
 *                                                                                             *
 *    This routine displays the bullet visual at the location specified.                       *
 *                                                                                             *
 * INPUT:   x,y   -- The center coordinate to render the bullet at.                            *
 *                                                                                             *
 *          window   -- The window to clip to.                                                 *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/20/1994 JLB : Created.                                                                 *
 *   06/27/1994 JLB : Takes a window clipping parameter.                                       *
 *   01/08/1995 JLB : Handles translucent colors if necessary.                                 *
 *=============================================================================================*/
void BulletClass::Draw_It(Point2D const & point, Rect const & cliprect) const
{
	if (SpawnNextAnim) return;

	if (Scen->Special.IsFogOfWar && Map.Is_Fogged(PositionCoord)) return;

	/*
	**	Certain projectiles aren't visible. This includes small bullets (which are actually
	**	invisible) and flame thrower flames (which are rendered as an animation instead of a projectile).
	*/
	if (Class->IsInvisible) return;

	if (Class->IsVoxel) {
		Matrix3D matrix(true);
		matrix.Rotate_Z(GpuDraw_Facing_Radian(Velocity.Get_Yaw()));
		matrix.Rotate_Y(-GpuDraw_Facing_Radian(Velocity.Get_Pitch()));
		Draw_Voxel(Class->Voxel, Get_Isometric_View_Matrix() * matrix, point, cliprect, 0, SHAPE_ALPHA, NORMAL_LIGHT);

	} else {

		/*
		**	If there is no shape loaded for this object, then
		**	it obviously can't be rendered -- just bail.
		*/
		ShapeSet const * shapeptr = (ShapeSet const *)Get_Image_Data();
		if (shapeptr == NULL) return;

		/*
		**	Get the basic shape number for this projectile.
		*/
		int shapenum = Shape_Number();

		int height_agl = HeightAGL;
		int height_gl = Map.Get_Height_GL(PositionCoord);

		if (!IsOnBridge && Map[(Coord const &)PositionCoord].IsUnderBridge && height_agl >= BRIDGE_LEPTON_HEIGHT) {
			height_agl -= BRIDGE_LEPTON_HEIGHT;
			height_gl += BRIDGE_LEPTON_HEIGHT;
		}

		/*
		**	For flying projectiles, draw the shadow and adjust the actual projectile body
		**	render position. Shadow=no draws none (BulletClass::DrawIt, 0x46830E).
		*/
		if (height_agl > 0 && Class->IsShadow) {
			Point2D shadowpoint = point + Point2D(0, TacticalMap->Z_Lepton_To_Pixel(height_agl));
			Draw_Shape(*LogicalSurface, *NormalDrawer, shapeptr, shapenum, shadowpoint, cliprect, ShapeFlags_Type(SHAPE_DARKEN|SHAPE_CENTER|SHAPE_WIN_REL|SHAPE_ZGRAD), 0, -10 - TacticalMap->Z_Lepton_To_Pixel(height_gl));
		}

		/*
		**	Draw the main body of the projectile.
		*/
		Draw_Shape(*LogicalSurface, *Body_Drawer(), shapeptr, shapenum, point, cliprect, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL|SHAPE_ALPHA|SHAPE_ZGRAD), 0, -30 - TacticalMap->Z_Lepton_To_Pixel(Height) + Class->Keys.ZAdjust);
	}
}


/***********************************************************************************************
 * BulletClass::Detach -- Removes specified target from this bullet's targeting system.        *
 *                                                                                             *
 *    When an object is removed from the game system, it must be removed all targeting and     *
 *    tracking systems as well. This routine is used to remove the specified object from the   *
 *    bullet. If the object isn't part of this bullet's tracking system, then no action is     *
 *    performed.                                                                               *
 *                                                                                             *
 * INPUT:   target   -- The target to remove from this tracking system.                        *
 *                                                                                             *
 *          all      -- Is the target going away for good as opposed to just cloaking/hiding?  *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/24/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void BulletClass::Detach(AbstractClass const * target, bool all)
{
	BASECLASS::Detach(target, all);

#if 0
	ObjectClass * obj = As_Object(target);
	if (Payback != NULL && obj == Payback) {

		/*
		**	If we're being called as a result of the dog that fired us being put
		**	in limbo, then don't detach.  If for any other reason, detach.
		*/
		if (Payback->What_Am_I() != RTTI_INFANTRY || !((InfantryClass *)Payback)->Class->IsDog) {
			Set_Ref(this, Payback, 0);
		}
	}

	if (all && target == TarCom) {
		Set_Ref(this, TarCom, NULL);
	}
#endif

	if (Payback == target) {
		Set_Ref(this, Payback, NULL);
	}
	if (TarCom == target) {
		// A target on the ground leaves the shot its cell to hit; one in the air is lost (BulletClass::PointerExpired, 0x4684E0).
		CellClass * under = NULL;
		if (target != NULL && ScenarioInit == 0 && !ObjectTeardown::Is_Active() && !target->In_Air()) {
			Coord const spot = target->Center_Coord();
			under = Map.Holds_Cell(spot) ? &Map[spot] : NULL;
		}
		Set_Ref(this, TarCom, under);
	}
	if (Class == target) {
		Class = NULL;
	}
	if (NextAnim == target) {
		NextAnim = NULL;
	}
	if (AttachedSystem == target) {
		Set_Ref(this, AttachedSystem, NULL);
	}
}


/***********************************************************************************************
 * BulletClass::Unlimbo -- Transitions a bullet object into the game render/logic system.      *
 *                                                                                             *
 *    This routine is used to take a bullet object that is in limbo and transition it to the   *
 *    game system. A bullet object so transitioned, will be drawn and logic processing         *
 *    performed. In effect, it comes into existence.                                           *
 *                                                                                             *
 * INPUT:   coord -- The location where the bullet object is to appear.                        *
 *                                                                                             *
 *          dir   -- The initial facing for the bullet object.                                 *
 *                                                                                             *
 * OUTPUT:  bool; Was the unlimbo successful?                                                  *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/10/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool BulletClass::Unlimbo(Coord const & coord, TVelocity3D<double> const & velocity)
{
	/*
	**	Try to unlimbo the bullet as far as the base class is concerned. Use the already
	**	set direction and strength if the "punt" values were passed in. This allows a bullet
	**	to be setup prior to being launched.
	*/
	bool const sinks = Class->Keys.IsParachuted;
	if (sinks ? Paradrop(coord) : BASECLASS::Unlimbo(coord)) {
		Velocity = velocity;
		if (sinks && IsAnimAttached) {
			ParachuteFall = 0;
			Velocity.Set(0.0, 0.0, 0.0);
		}
		SourceCoord = coord;
		LastCell = coord.As_Cell();
		Map.Remove(this);

		Coord tcoord = TarCom->As_Coord();
		TargetCoord = TarCom->Center_Coord();

		/*
		**	A flak shell that is invisible moves its aim point (BulletClass::MoveTo, 0x468670). The
		**	spread takes a share of twice BallisticScatter that grows with the distance from the
		**	launch point to the target, over the range of the bullet's weapon.
		*/
		if (AutoTest_Active() && TarCom != NULL && Class->FlakScatter) {
			ObjectClass const * victim = dynamic_cast<ObjectClass const *>(TarCom);
			if (victim != NULL) {
				DebugString("AUTOTEST flak aimed at %s height %d down %d in air %d on ground %d coord %d,%d,%d\n", victim->Class_Of()->Name(), victim->HeightAGL, (int)victim->IsDown, (int)victim->In_Air(), (int)victim->On_Ground(), tcoord.X, tcoord.Y, tcoord.Z);
			}
		}
		if (Class->FlakScatter && Class->IsInvisible) {
			int const distance = Gamemd_Distance(coord, tcoord);
			int const range = Weapon != NULL ? Weapon->Range : 0;
			int const share = Scen->RandomNumber(0, Rule->BallisticScatter << 1);
			int const spread = range > 0 ? (share * distance) / range : 0;
			int const angle = Scen->RandomNumber(0, 0x7FFFFFFE);
			Coord const aim = tcoord;
			tcoord = Ballistic_Offset(tcoord, spread, angle);
			AUTOTEST_LOG("scatter moveto %s range %d dist %d spread %d angle %d: aim %d,%d -> %d,%d\n", Class->Name(), range, distance, spread, angle, aim.X, aim.Y, tcoord.X, tcoord.Y);
		}

		/*
		**	Possibly adjust the target if this projectile is inaccurate. This occurs whenever
		**	certain weapons are trained upon targets they were never designed to attack. Example: when
		**	turrets or anti-tank missiles are fired at infantry. Indirect
		**	fire is inherently inaccurate.
		*/
		if (IsInaccurate || Class->IsInaccurate ||
			(dynamic_cast<CellClass *>(TarCom) != NULL || dynamic_cast<InfantryClass *>(TarCom) != NULL) /*&& (Warhead == WARHEAD_AP || Class->IsFueled))*/) {
#if 0
			/*
			**	Inaccuracy for low velocity or homing projectiles manifests itself as a standard
			**	Circular Error of Probability (CEP) algorithm. High speed projectiles usually
			**	just overshoot the target by extending the straight line flight.
			*/
			if (/*Class->ROT != 0 ||*/ Class->IsArcing) {
				int scatterdist = (::Distance(coord, tcoord)/16)-CELL_LEPTON / 4;
				scatterdist = std::min(scatterdist, Rule->HomingScatter);
				scatterdist = std::max(scatterdist, 0);

				dir = (Dir256)((dir + (Random_Pick(0, 10)-5)) & DIR_MAX);
				tcoord = Coord_Scatter(tcoord, Random_Pick(0, scatterdist));
			} else {
				int scatterdist = (::Distance(coord, tcoord)/16)-CELL_LEPTON / 4;
				scatterdist = std::min(scatterdist, Rule->BallisticScatter);
				scatterdist = std::max(scatterdist, 0);
				tcoord = Move_Coord(tcoord, dir, Random_Pick(0, scatterdist));
			}
#endif
		}

		/*
		**	For very fast and invisible projectiles, just make the projectile exist at the target
		**	location and dispense with the actual flight.
		*/
		CellClass * const obstacle = Class->IsInvisible ? Class->Terrain_Obstacle(coord, tcoord, false) : NULL;
		if (obstacle != NULL) {
			PositionCoord = obstacle->Center_Coord();
			MaxSpeed = 0;
			Velocity.Set(0.0, 0.0, 0.0);
		} else if (Class->IsInvisible) {
			Coord firestorm_coord = Map.Firestorm_On_Path(coord, tcoord, Payback != NULL ? Payback->House : NULL);
			if (firestorm_coord == COORD_NONE) {
				PositionCoord = tcoord;
				MaxSpeed = 0;
				Velocity.Set_Speed(0);
			} else {
				firestorm_coord.Z = Map.Get_Height_GL(firestorm_coord);
				PositionCoord = firestorm_coord;
				BuildingClass * bptr = Map[firestorm_coord].Cell_Building();
				bptr->Crossing_Firestorm(this, false);
				Delete_Me();
			}
		}

		/*
		**	Arm the fuse.
		*/
		Fuse.Arm_Fuse(PositionCoord, tcoord, dynamic_cast<AircraftClass *>(TarCom) != NULL ? 0 : Class->Arming);

		if (Is_Homing()) {
			Velocity.Set_Speed(1);
		}

		if (IsActive && Class->Trajectory) {
			// Its blasts on the way count for the firer's house even when the firer is gone.
			if (Payback != NULL) {
				CreditedHouse = Payback->House;
			}
			Trajectory = TrajectoryClass::Create(*this);
			Trajectory->Launch();
		}

		// Ares supports only smoke systems here; another kind of system is not attached.
		if (IsActive && AttachedSystem == NULL && Class->AttachedSystem != NULL && Class->AttachedSystem->Behaves_Like() == PSYS_BEHAVIOR_SMOKE) {
			Set_Ref(this, AttachedSystem, new ParticleSystemClass(Class->AttachedSystem, PositionCoord, NULL, this));
			AUTOTEST_LOG("attached system %s on %s\n",Class->AttachedSystem->Name(), Class->Name());
		}

		if (IsActive) {
			Map.Submit(this);
		}
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * BulletClass::In_Which_Layer -- Fetches the layer that the bullet resides in.                *
 *                                                                                             *
 *    This examines the bullet to determine what rendering layer it should be in. The          *
 *    normal logic applies unless this is a torpedo. A torpedo is always in the surface        *
 *    layer.                                                                                   *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the render layer that this bullet should reside in.                   *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/10/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
LayerType BulletClass::In_Which_Layer(void) const
{
	return(LAYER_AIR);
}


// How far a Ranged projectile flies: its weapon's ProjectileRange, with what changes the range of the firer's weapon when
// ProjectileRange.ApplyModifiers (Phobos) says so.
int BulletClass::Flight_Range(void) const
{
	int const range = Weapon->ProjectileRange;
	std::optional<bool> const & own = Weapon->Keys.ProjectileRangeModified;
	bool const is_modified = own.value_or(Rule->WeaponDefault.ProjectileRangeModified.value_or(Are_Phobos_Rules()));
	return(is_modified && range > 0 && Payback != NULL ? Payback->Modified_Range(range, Weapon) : range);
}


// Is the bullet's target an aircraft or another techno in the air?
bool BulletClass::Target_Is_Airborne(void) const
{
	return(TarCom != NULL && (TarCom->RTTI == RTTI_AIRCRAFT || (TarCom->Is_Techno() && TarCom->In_Air())));
}


/***********************************************************************************************
 * BulletClass::Is_Forced_To_Explode -- Checks if bullet should explode NOW.                   *
 *                                                                                             *
 *    This routine will examine the bullet and where it is travelling in order to determine    *
 *    if it should prematurely explode. Typical of this would be when a bullet hits a wall     *
 *    or a torpedo hits a ship -- regardless of where the projectile was originally aimed.     *
 *                                                                                             *
 * INPUT:   coord -- The new coordinate to place the bullet at presuming it is forced to       *
 *                   explode and a modification of the bullet's coordinate is needed.          *
 *                   Otherwise, the coordinate is not modified.                                *
 *                                                                                             *
 * OUTPUT:  bool; Should the bullet explode now?                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/10/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool BulletClass::Is_Forced_To_Explode(Coord & coord) const
{
	coord = PositionCoord;
	CellClass const * cellptr = &Map[coord];
	int height = HeightAGL;

	/*
	 * A SubjectToCliffs projectile stops on entering a cell at least four levels above the one it
	 * left and above its firer's cell. A SubjectToWalls one stops at a wall short of its target's
	 * cell, unless it was fired from higher ground than the target or AlliedWallTransparency lets
	 * it through a wall its owner is allied with (BulletClass::AI, 0x468BEC, and 0x4CC360).
	 */
	if (SourceCoord != COORD_NONE && LastCell != CELL_NONE) {
		CellClass const * source = &Map[SourceCoord];
		if (Class->IsSubjectToCliffs && cellptr->Height - Map[LastCell].Height >= 4 && cellptr->Height > source->Height) {
			return(true);
		}
		if (Class->IsSubjectToWalls && cellptr->Overlay != OVERLAY_NONE && OverlayTypes[cellptr->Overlay]->IsWall) {
			CellClass const * target = TarCom != NULL ? &Map[TarCom->Center_Coord()] : cellptr;
			bool const allied = Rule->IsAlliedWallTransparency && Payback != NULL && cellptr->Owner != HOUSE_NONE
				&& cellptr->Owner < Houses.Count() && Payback->House->Is_Ally(Houses[cellptr->Owner]);
			if (cellptr != target && source->Height <= target->Height && !allied) {
				return(true);
			}
		}
	}

	// A SubjectToBuildings projectile stops in a cell whose building is solid up to the projectile's height. The building that
	// fired it never stops it, nor does an ally's building under AlliedSolidTransparency, nor an open gate (Ares).
	if (Class->IsSubjectToBuildings) {
		BuildingClass const * building = cellptr->Cell_Building();
		if (building != NULL && building != Payback && building->Class->SolidHeight != 0 && !(building->Class->IsGate && building->Is_Gate_Open())
			&& !(Rule->IsAlliedSolidTransparency && Payback != NULL && Payback->House->Is_Ally(building->House))
			&& ProjectileRules::Building_Stops(ProjectileRules::Solid_Height(building->Class->SolidHeight, building->Class->ZHeight, LEVEL_LEPTON_H), height)) {
			return(true);
		}
	}

	// A Level projectile, a torpedo, stops at the first cell whose tile is no water (BulletClass::AI, 0x468D08), unless
	// SubjectToLand or SubjectToWater is set. Those two burst a projectile a frame after it got to such a cell (Phobos).
	if (!Class->Keys.Has_Terrain_Rule()) {
		if (Class->IsLevel && !cellptr->Is_Tile_Water()) {
			return(true);
		}
	} else if (LastCell != CELL_NONE && Class->Keys.Is_Burst_Over(Map[LastCell])) {
		return(true);
	}

	// A projectile flying on below the ground bursts four levels down; a flak shell bursts as soon as it is
	// below the ground and its target's center (BulletClass::AI, 0x468C86 and 0x468CAB).
	if (height <= -4 * LEVEL_LEPTON_H) {
		return(true);
	}
	if (Class->FlakScatter && TarCom != NULL && PositionCoord.Z < TarCom->Center_Coord().Z && height < 0) {
		return(true);
	}

	/*
	**	Bullets are generally more effective when they are fired at aircraft.
	*/
	if (Class->IsAntiAircraft && Trajectory == nullptr && Target_Is_Airborne() &&
		Distance(TarCom) < CELL_LEPTON / 2) {

		return(true);
	}

	/*
	**	No reason for forced explosion was detected, so return 'false' to
	**	indicate that no forced explosion is required.
	*/
	return(false);
}


/***********************************************************************************************
 * BulletClass::Bullet_Explodes -- Performs bullet explosion logic.                            *
 *                                                                                             *
 *    This handles the exploding bullet action. It will generate the animation and the         *
 *    damage as necessary.                                                                     *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   The bullet should be deleted after this routine is called.                      *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/10/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void BulletClass::Bullet_Explodes(bool forced)
{
	Coord coord = PositionCoord;
	TechnoClass *target = NULL;
	if (TarCom != NULL && TarCom->In_Air()) {
		target = (TechnoClass *)TarCom;
	}

	// A trajectory has moved its projectile to the target if it is to strike it, so the looser rules below do not apply.
	bool const keeps_place = Trajectory != nullptr && !Trajectory->IsSnappedToTarget;

	if (TarCom != NULL) {
		//if (::Distance(coord, TarCom->Center_Coord()) < 32) {
		Coord c = coord - TarCom->Center_Coord();
		if (c.Gamemd_Length() < 32) {
			if ((!Class->IsAirburst || keeps_place) && !Class->IsInaccurate) {
				coord = TarCom->Center_Coord();
			}
		}
	}

	if (!Warhead->Is_EM_Pulse()) {
		if (!Class->Detonates_Once() || keeps_place) {
			// Airburst and Inaccurate shells blast where they stand (BulletClass::Explode, 0x468DC7 and 0x468EB9).
			if (!forced && !keeps_place && !Class->IsArcing && !Is_Homing() && !Class->IsAirburst && !Class->IsInaccurate && Fuse.Fuse_Target() != COORD_NONE) {
				coord = Fuse.Fuse_Target();
			}

			if (!Class->IsInaccurate) {
				if (target != NULL && target->In_Which_Layer() != LAYER_GROUND) {
					if (Distance(TarCom) < CELL_LEPTON / 2) {
						coord = target->Target_Coord();
					}
				} else {
					if (TarCom != NULL && Distance(TarCom) < 42) {
						coord = TarCom->As_Coord();
					}
				}
			}
		}
	}

	ObjectClass * const traced = TraceShots && TarCom != NULL ? TarCom->As_ObjectClass() : NULL;
	int const traced_strength = traced != NULL ? traced->Strength : 0;
	Coord const blast = coord;

	if (!Class->Detonates_Once()) {
		Coord newcoord = coord;
		for (int i = 0; i < Class->Cluster; i++) {
			Detonate(coord);
			if (!IsActive) {
				break;
			}
			coord = Coord_Scatter(newcoord, Random_Pick(Class->ClusterScatterMin, Class->ClusterScatterMax));
		}
	} else {
		Detonate(coord);
	}

	if (TraceShots) {
		Trace_Shot(blast, traced, traced_strength);
	}
}


// Writes a SHOTTRACE line for a projectile that has burst at blast. The shot hit when its target object lost strength or
// was destroyed; the offset is from the target's center. A target object must still be in memory, which holds within
// the frame of its destruction.
void BulletClass::Trace_Shot(Coord const & blast, ObjectClass const * target, int strength_before) const
{
	Coord const aim = target != NULL ? target->Center_Coord() : (TarCom != NULL ? TarCom->Center_Coord() : blast);
	bool const hit = target != NULL && (!target->IsActive || target->Strength < strength_before);
	Cell const from = SourceCoord != COORD_NONE ? SourceCoord.As_Cell() : CELL_NONE;
	DebugString("SHOTTRACE frame %d %s %s by %s from %d,%d at %s %d,%d %s off %d,%d,%d cells %d,%d agl %d tagl %d\n",
		(int)Frame, Weapon != NULL ? Weapon->Name() : "-", Class->Name(), Payback != NULL ? Payback->Class_Of()->Name() : "-",
		(int)from.X, (int)from.Y, target != NULL ? target->Class_Of()->Name() : "cell", (int)aim.As_Cell().X, (int)aim.As_Cell().Y,
		target == NULL ? "ground" : (hit ? "hit" : "miss"), blast.X - aim.X, blast.Y - aim.Y, blast.Z - aim.Z,
		(int)blast.As_Cell().X - (int)aim.As_Cell().X, (int)blast.As_Cell().Y - (int)aim.As_Cell().Y,
		blast.Z - Map.Get_Height_GL(blast), target != NULL ? target->HeightAGL : 0);
}


/*
 * Throws the debris of a warhead with MaxDebris above zero at origin. The random draws and their
 * order follow BulletClass::Detonate (0x469D06): the piece count, one draw per step through the
 * voxel types, then one per metallic piece. A different order changes which pieces appear and
 * desynchronizes the simulation.
 */
static void Throw_Warhead_Debris(WarheadTypeClass const * warhead, Coord const & origin)
{
	int const types = warhead->DebrisTypes.Count();
	int remaining = Debris_Count(warhead->Debris, warhead->MinDebris, warhead->MaxDebris);
	int voxels = 0;
	int metallic = 0;

	if (types > 0) {
		voxels = Throw_Counted_Debris(warhead->Debris, warhead->DebrisTypes, warhead->DebrisMaximums, remaining, origin, NULL);
	}

	// Metallic pieces come from the DebrisAnims of the warhead or the rules list only when the warhead names no voxel type, and sit 20 leptons up.
	TypeList<AnimTypeClass const *> const & anims = warhead->Blast.DebrisAnims.Count() > 0 ? warhead->Blast.DebrisAnims : Rule->MetallicDebris;
	if (types == 0 && remaining > 0 && anims.Count() > 0) {
		Coord const piece_origin = origin + Coord(0, 0, 20);
		for (; remaining > 0; remaining--) {
			int const pick = Scen->RandomNumber(0, anims.Count() - 1);
			new AnimClass(anims[pick], piece_origin, 0, 1, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL), 0);
			metallic++;
		}
	}

	AUTOTEST_LOG("debris %s voxel %d metallic %d at %d,%d,%d\n", warhead->Name(), voxels, metallic, origin.X, origin.Y, origin.Z);
}


// A unit standing in the bunker it is still radio-linked to is not lifted (BulletClass::Detonate; radio contact 0x65AD30,
// cell building 0x47C520).
static bool Is_In_Own_Bunker(TechnoClass const * unit)
{
	BuildingClass const * bunker = Linked_Building_Underfoot(unit);
	return(bunker != NULL && bunker->Class->IsBunker);
}


/// <summary>
/// Detonates a projectile that was never launched, with its position set to the blast point first so the land
/// type, animation, debris, shrapnel, airburst and split read the blast point rather than cell 0,0.
/// </summary>
void BulletClass::Detonate_Placed(Coord const & coord)
{
	PositionCoord = coord;
	Detonate(coord);
}


/// <summary>
/// Whether the target refuses the warhead by its strength, rank or owner, so that the shot bursts without shrapnel,
/// screen shake, radiation or damage. Shrapnel.ObeyWarheadTriggerConditions=no turns this off.
/// Adapted from Phobos (GPL-3.0), its hook at 0x4690D4.
/// </summary>
bool BulletClass::Is_Target_Refused(WarheadTypeClass const & warhead) const
{
	TechnoClass const * const target = TarCom != NULL ? TarCom->As_TechnoClass() : NULL;
	return(target != NULL && Class->Keys.ShrapnelObeyWarheadConditions.value_or(Rule->ProjectileDefault.IsShrapnelObeyWarheadConditions)
		&& !Warhead_Accepts_Target(&warhead, target, Payback));
}


/// <summary>
/// Performs the projectile's damage effect at the location specified.
/// This routine applies whatever the warhead calls for -- an electromagnetic pulse, a
/// tiberium web, or ordinary blast damage -- and then spawns the impact animation and any
/// lighting flash. Cluster projectiles use this moment to choose their sub-targets and
/// launch their bomblets.
/// </summary>
/// <param name="coord">The location that the projectile detonates at.</param>
void BulletClass::Detonate(Coord const & coord)
{
	if (Class->FlakScatter) {
		AUTOTEST_LOG("flak impact %s at %d,%d,%d\n", Class->Name(), coord.X, coord.Y, coord.Z);
	}
	if (AutoTest_Active()) {
		Coord const aim = Fuse.Fuse_Target();
		int const from_target = TarCom != NULL ? coord.Gamemd_Distance_To(TarCom->Center_Coord()) : -1;
		AUTOTEST_LOG("detonate frame %d %s at %d,%d,%d aim %d,%d,%d target %d\n", Frame, Class->Name(), coord.X, coord.Y, coord.Z, aim.X, aim.Y, aim.Z, from_target);
	}

	if (Warhead->Shot.IsEverywhere && Detonate_Everywhere()) {
		return;
	}

	Intercept_Projectiles(coord);

	WarheadTypeClass * warhead = Warhead;
	bool nullified = false;
	bool is_blast_dealt = false;
	if (AutoTest_Active() && stricmp(warhead->Name(), "NUKE") == 0) {
		DebugString("AUTOTEST nuke detonates at frame %d at %d,%d,%d\n", Frame, coord.X, coord.Y, coord.Z);
	}

	// The NUKE warhead flashed when its build-up started (Start_Nuke_Blast); any other warhead flashes as it goes off.
	if (stricmp(warhead->Name(), "NUKE") != 0 && warhead->Nuke_Flash_Duration() > 0) {
		NukeFlashClass::Start(nullptr, warhead->Nuke_Flash_Duration());
	}

	// A DirectRocker warhead that strikes a unit rocks it instead of blasting it (BulletClass::Detonate, 0x46978E).
	bool const direct_rocks = warhead->IsDirectRocker && !warhead->IsAirstrike && Is_Target_Unit(TarCom);

	// The warheads that gamemd tests before its damage step throw no shrapnel (BulletClass::Detonate, 0x469210).
	bool const throws_shrapnel = !warhead->IsNukeMaker && !warhead->IsMindControl && !warhead->IsMakesDisguise
		&& !warhead->IsIvanBomb && !warhead->IsElectricAssault && !warhead->IsLocomotor && !warhead->IsBombDisarm
		&& !warhead->IsParasite && !warhead->IsTemporal && !warhead->IsAirstrike && !direct_rocks;
	bool const is_refused = Is_Target_Refused(*warhead);
	if (Class->ShrapnelWeapon != NULL && throws_shrapnel && !is_refused) {
		Shrapnel();
	}

	// The detonation starts a screen shake drawn from the warhead's Shake ranges (BulletClass::Detonate, 0x469210).
	bool const shakes = !is_refused && Shakes_Screen(warhead, coord);
	if (shakes && (warhead->ShakeXlo != 0 || warhead->ShakeXhi != 0)) {
		Map.ScreenX = NonCriticalRandomNumber(warhead->ShakeXlo, warhead->ShakeXhi);
	}
	if (shakes && (warhead->ShakeYlo != 0 || warhead->ShakeYhi != 0)) {
		Map.ScreenY = NonCriticalRandomNumber(warhead->ShakeYlo, warhead->ShakeYhi);
	}

	// A weapon with RadLevel leaves radiation reaching its warhead's CellSpread (BulletClass::Detonate, 0x469210).
	if (Weapon != NULL && Weapon->RadLevel > 0 && !is_refused) {
		RadSiteClass::Irradiate(coord, (int)warhead->CellSpread, Weapon->RadLevel, Weapon->RadType, Payback != NULL ? Payback->House : CreditedHouse, Payback);
	}

	// Phobos attaches effects and deals critical hits before the warhead's own damage, so a critical hit can finish a
	// target the blast would not.
	bool critical = false;
	if (Has_Burst_Effects(warhead)) {
		critical = Apply_Burst_Effects({
			.Warhead = warhead,
			.Where = coord,
			.Damage = Strength,
			.Firer = Payback,
			.House = Payback != NULL ? Payback->House : CreditedHouse,
			.Target = TarCom,
			.Projectile = Class,
			.IsIntercepted = (InterceptFlags & INTERCEPT_INTERCEPTED) != 0,
		});
	}

	// The warhead effect that applies takes the shot; the blast damage below runs only when none does.
	// Nullified is set only by that blast damage.
	if (!is_refused && !Apply_Warhead_Effect(coord, warhead, direct_rocks)) {
		/*
		**	Non-aircraft targets apply damage to the ground.
		*/
		// A projectile with no firer that carries a house, as an animation's Weapon does, attacks for that house.
		nullified = Blast_Damage(coord, Strength, Payback, warhead, true, Payback != NULL ? Payback->House : CreditedHouse, NULL, Class, Payback == NULL);
		is_blast_dealt = true;
		if (!IsActive) return;
	}

	if (warhead->Shot.IsFirerLanded && Payback != NULL && Payback->IsInLimbo && !warhead->IsParasite) {
		Land_Firer(coord);
		if (!IsActive) return;
	}

	Coord blast_coord = coord;

	/*
	**	For projectiles that are invisible while travelling toward the target,
	**	allow scatter effect for the impact animation.
	*/
	if (Class->IsInvisible) {
		blast_coord = Coord_Scatter(blast_coord, CELL_LEPTON / 8);
	}

	/*
	**	Fetch the land type that the explosion will be upon. Special case for
	**	flying aircraft targets, their land type will be LAND_NONE.
	*/
	LandType land = LAND_NONE;
	if (blast_coord.Z - Map.Get_Height_GL(blast_coord) < 2 * LEVEL_LEPTON_H) {
		land = Map[(Coord const &)PositionCoord].Land_Type();
	}
	if (is_blast_dealt && !nullified) {
		land = Burst_Land_Type(Warhead, PositionCoord, land);
	}

	// gamemd selects the blast animation before it checks for a nullified shot, so an EMEffect warhead draws its random animation either way (BulletClass::Detonate, 0x469BCF).
	const AnimTypeClass * anim = Combat_Anim(Strength, Warhead, land, PositionCoord, critical);
	AUTOTEST_LOG("explode frame %d %s warhead %s land %d damage %d anim %s at %d,%d,%d\n", (int)Frame, Class->Name(), Warhead != NULL ? Warhead->Name() : "none", (int)land, Strength, anim != NULL ? anim->Name() : "none", PositionCoord.X, PositionCoord.Y, PositionCoord.Z);

	// A shot the Iron Curtain turned away shows WeaponNullifyAnim alone, with no light, blast or debris (BulletClass::Detonate, 0x469BDE and 0x46A2A1).
	if (nullified) {
		anim = Rule->WeaponNullifyAnim;
	}

	else if (IsBright) {
		int disabled = 0;
		if (Warhead != NULL) {
			if (Warhead->IsCLDisableRed) disabled |= SpotLightClass::DISABLE_RED;
			if (Warhead->IsCLDisableGreen) disabled |= SpotLightClass::DISABLE_GREEN;
			if (Warhead->IsCLDisableBlue) disabled |= SpotLightClass::DISABLE_BLUE;
		}
		Combat_Lighting(blast_coord, Strength, Warhead, true, disabled);
	}

	if (anim != NULL) {
		bool shown = true;
		if (nullified) {
			new AnimClass(anim, blast_coord, 0, 1, ShapeFlags_Type(SHAPE_ZGRAD|SHAPE_WIN_REL|SHAPE_CENTER), Get_Explosion_Z(blast_coord));
		} else {
			shown = Create_Blast_Anims(Payback, Warhead, anim, blast_coord, Is_Splash(Warhead, land, PositionCoord), critical);
		}
		/*
		**	Special case trap: if they're making the nuclear explosion,
		**	and no anim is available, force the nuclear damage anyway
		**	because nuke damage is done in the middle of the animation
		**	and if there's no animation, there won't be any damage.
		*/
		if (!shown && !nullified && Warhead == Rule->NukeWarhead) {
			HousesType house = HOUSE_NONE;
			if (Payback) {
				house = Payback->House->Class->House;
			}
			AnimClass::Do_Atom_Damage(house, blast_coord);
		}
	}

	// Debris follows the blast. A nullified shot throws none, but the splitting below still runs, since gamemd repeats the clusters from BulletClass::Explode (BulletClass::Detonate, 0x469D06).
	bool const sinks = Map[(Coord const &)PositionCoord].Land_Type() == LAND_WATER && warhead->Blast.IsDebrisConventional.value_or(Rule->WarheadDefault.General.IsDebrisConventional);
	if (!nullified && warhead->MaxDebris > 0 && !sinks) {
		Throw_Warhead_Debris(warhead, PositionCoord);
	}

	if (Weapon != NULL && Weapon->ExtraWarheads.Count() > 0) {
		Detonate_Extra_Warheads(coord);
		if (!IsActive) {
			return;
		}
	}

	if (Class->Keys.ReturnWeapon != NULL && Payback != NULL) {
		Fire_Return_Weapon();
	}

	if (Class->Bursts_Over_Cells()) {
		Airburst();
	}

	if (Class->IsSplits) {
		Split();
	}
}


/// <summary>
/// Sets off the firing weapon's ExtraWarheads where this projectile burst, after its own warhead (Phobos). Without
/// ExtraWarheads.RollChances each listed warhead goes off in turn; with it, each roll that succeeds picks one warhead
/// by that roll's weights. Either way a warhead goes off only on its ExtraWarheads.DetonationChances.
/// </summary>
void BulletClass::Detonate_Extra_Warheads(Coord const & coord)
{
	WeaponTypeClass const * weapon = Weapon;
	if (weapon->ExtraWarheadsRollChances.empty()) {
		for (int index = 0; index < weapon->ExtraWarheads.Count() && IsActive; index++) {
			Detonate_Extra_Warhead(coord, index);
		}
		return;
	}
	std::span<std::vector<int> const> const all_weights(weapon->ExtraWarheadsRandomWeights);
	for (size_t roll = 0; roll < weapon->ExtraWarheadsRollChances.size() && IsActive; roll++) {
		if (Random_Double(0.0, 1.0) >= weapon->ExtraWarheadsRollChances[roll]) {
			continue;
		}
		std::vector<int> const empty;
		std::vector<int> const & weights = all_weights.empty() ? empty : all_weights[roll < all_weights.size() ? roll : all_weights.size() - 1];
		int const sum = PhobosRules::Weight_Sum(weights);
		int const index = sum > 0 ? PhobosRules::Weighted_Index(weights, Random_Pick(0, sum - 1)) : -1;
		if (index >= 0 && index < weapon->ExtraWarheads.Count()) {
			Detonate_Extra_Warhead(coord, index);
		}
	}
}


// The rules' Invisible projectile, which Phobos bursts for a full detonation of a lone warhead, or NULL without one.
static BulletTypeClass const * Invisible_Bullet_Type(void)
{
	for (int index = 0; index < BulletTypes.Count(); index++) {
		if (stricmp(BulletTypes[index]->Name(), "Invisible") == 0) {
			return(BulletTypes[index]);
		}
	}
	return(NULL);
}


/// <summary>
/// Sets off one of the firing weapon's ExtraWarheads at the point, on its detonation chance. A full detonation is a
/// burst of an Invisible projectile with no weapon, so its animation, light and debris show; otherwise the warhead
/// only deals its blast damage.
/// </summary>
void BulletClass::Detonate_Extra_Warhead(Coord const & coord, int index)
{
	WeaponTypeClass const * weapon = Weapon;
	WarheadTypeClass const * warhead = weapon->ExtraWarheads[index];
	if (warhead == NULL) {
		return;
	}
	double const chance = PhobosRules::List_Entry<double>(weapon->ExtraWarheadsDetonationChances, (size_t)index, 1.0);
	if (chance < 1.0 && Random_Double(0.0, 1.0) >= chance) {
		return;
	}
	int const damage = PhobosRules::List_Entry<int>(weapon->ExtraWarheadsDamageOverrides, (size_t)index, weapon->Attack);
	bool const full = PhobosRules::List_Entry<int>(weapon->ExtraWarheadsFullDetonation, (size_t)index, 1) != 0;
	AUTOTEST_LOG("extra warhead %s of %s damage %d full %d at %d,%d,%d\n", warhead->Name(), weapon->Name(), damage, (int)(full && Invisible_Bullet_Type() != NULL), coord.X, coord.Y, coord.Z);
	Detonate_Lone_Warhead(coord, TarCom, warhead, damage, full, weapon->IsBright);
}


// Sets off a warhead for this projectile's firer at the point, aimed at the target, as Detonate_Warhead_At does.
void BulletClass::Detonate_Lone_Warhead(Coord const & coord, AbstractClass * target, WarheadTypeClass const * warhead, int damage, bool full, bool bright)
{
	Detonate_Warhead_At(coord, target, warhead, damage, Payback, Payback != NULL ? Payback->House : CreditedHouse, full, bright, Class);
}


/// <summary>
/// Sets off a warhead for the firer and house at the point, aimed at the target. A full detonation is a burst of an
/// Invisible projectile with no weapon, so its animation, light and debris show; when it is not full, or the rules
/// have no Invisible projectile, the warhead only deals its blast damage, as from the projectile type given.
/// </summary>
void Detonate_Warhead_At(Coord const & coord, AbstractClass * target, WarheadTypeClass const * warhead, int damage, TechnoClass * firer, HouseClass * house, bool full, bool bright, BulletTypeClass const * projectile)
{
	BulletTypeClass const * dummy = full ? Invisible_Bullet_Type() : NULL;
	if (dummy != NULL) {
		BulletClass * bullet = Create_Bullet(dummy, target, firer, damage, warhead, 0, bright);
		if (bullet != NULL) {
			bullet->CreditedHouse = house;
			bullet->Detonate_Placed(coord);
			delete bullet;
		}
		return;
	}
	if (Has_Burst_Effects(warhead)) {
		Apply_Burst_Effects({.Warhead = warhead, .Where = coord, .Damage = damage, .Firer = firer, .House = house, .Target = target, .Projectile = projectile});
	}
	Blast_Damage(coord, damage, firer, warhead, true, house, NULL, projectile, firer == NULL);
}


/// <summary>
/// Applies the warhead effect that takes the shot. The warhead's flags are tested in gamemd's order and the
/// first one set takes the shot (BulletClass::Detonate, 0x469211 to 0x469A2C). Returns true when an effect took
/// the shot, so the blast damage is skipped, and false when the warhead is an ordinary blast.
/// </summary>
bool BulletClass::Apply_Warhead_Effect(Coord const & coord, WarheadTypeClass * warhead, bool direct_rocks)
{
	// An Abductor weapon pulls a target it can take into the firer's hold instead of hurting it.
	if (Weapon != NULL && Weapon->IsAbductor && !(Weapon->IsAbductTemporal && warhead->IsTemporal) && Payback != NULL && Payback->Abduct(TarCom, Weapon)) {
		return(true);
	}

	// EMEffect and Webby are not in gamemd's chain, so they come last.
	/*
	 * A mind control warhead takes its target over for the firer instead of hurting it, with
	 * YuriMindControlSound when either side is the player's (BulletClass::Detonate, 0x469210).
	 */
	if (warhead->IsMindControl) {
		TechnoClass * target = dynamic_cast<TechnoClass *>(TarCom);
		bool const permanent = warhead->IsMindControlPermanent;
		if (Payback != NULL && (permanent || Payback->CaptureManager) && target != NULL) {
			// The hit offers the target's tag the attacked events before the capture is tried (BulletClass::Detonate, 0x469210).
			if (target->IsActive && target->Tag != NULL) {
				target->Tag->Spring(TEVENT_ATTACKED, target, CELL_NONE, false, Payback);
				if (target->IsActive && target->Tag != NULL) {
					target->Tag->Spring(TEVENT_ATTACKED_BY, target, CELL_NONE, false, Payback);
				}
			}
			bool const players = Payback->House->Is_Player_Control() || target->House->Is_Player_Control();
			bool const taken = target->IsActive && (permanent ? Capture_Permanently(Payback, target, warhead->Is_Mind_Control_Removal_Silent(true)) : Payback->CaptureManager->Capture_Unit(target, warhead));
			if (taken && players) {
				Sound_Effect(Rule->YuriMindControlSound, target->PositionCoord);
			}
		}
	}

	/*
	 * An Ivan bomb warhead fixes a time bomb to the target (BulletClass::Detonate, 0x469370).
	 */
	else if (warhead->IsIvanBomb) {
		TechnoClass * target = dynamic_cast<TechnoClass *>(TarCom);
		if (target != NULL) {
			target->Plant_Bomb(Payback, Weapon);
		}
	}

	// Matches only an overpowerable building. The empty body takes the shot, so the arms below it are skipped.
	else if (warhead->IsElectricAssault && dynamic_cast<BuildingClass *>(TarCom) != NULL && static_cast<BuildingClass *>(TarCom)->Class->IsOverpowerable) {
	}

	/*
	 * A parasite warhead puts its firer inside the target (BulletClass::Detonate, 0x469210).
	 */
	else if (warhead->IsParasite) {
		if (Payback != NULL && Payback->ParasiteImUsing) {
			Payback->ParasiteImUsing->Try_Infect(dynamic_cast<TechnoClass *>(TarCom));
		}
	}

	/*
	 * A temporal warhead starts its firer's warp on the target instead of hurting it. A foot that
	 * is not in the ground layer, such as an aircraft in flight, is left alone
	 * (BulletClass::Detonate, 0x469210 and 0x46967C).
	 */
	else if (warhead->IsTemporal) {
		TechnoClass * target = dynamic_cast<TechnoClass *>(TarCom);
		bool const on_ground = target == NULL || !target->Is_Foot() || static_cast<FootClass *>(target)->In_Which_Layer() == LAYER_GROUND;
		if (Payback != NULL && Payback->TemporalImUsing && target != NULL && on_ground) {
			Payback->TemporalImUsing->Fire(target);
		}
	}

	/*
	 * A locomotor warhead lifts the vehicle it hits instead of hurting it (BulletClass::Detonate, 0x469210).
	 */
	else if (warhead->IsLocomotor) {
		TechnoClass * target = dynamic_cast<TechnoClass *>(TarCom);
		// The firer lets go of what it holds before the target is checked, so a hit that lifts nothing still releases it (BulletClass::Detonate, 0x469210).
		if (Payback != NULL && Payback->LocomotorTarget != target && Payback->LocomotorSource == NULL && !Payback->IsAttackedByLocomotor) {
			// A unit standing in the war factory or the bunker it is still radio-linked to is not lifted (BulletClass::Detonate, 0x469579).
			bool const in_structure = Is_On_Own_Weapons_Factory(target) || Is_In_Own_Bunker(target);
			Payback->Release_Locomotor(false);
			// A unit or aircraft is lifted only from the ground layer, when it is not already held or under an Iron
			// Curtain, and only when it weighs less than the bullet's strength (BulletClass::Detonate, 0x469648).
			if (target != NULL && target != Payback && target->Is_Foot() && (target->RTTI == RTTI_UNIT || target->RTTI == RTTI_AIRCRAFT)
				&& !in_structure && !target->IsAttackedByLocomotor && !target->Is_Iron_Curtained()
				&& static_cast<FootClass *>(target)->In_Which_Layer() == LAYER_GROUND && target->TClass->Weight < Strength) {
				target->Imbue_Locomotor(Payback, warhead);
			}
		}
	}

	// An Airstrike warhead does no damage: when its designator detonates on a techno, the firer calls its planes onto it. The shot then goes on to the blast and debris, skipping the damage branches (BulletClass::Detonate, 0x469754 to 0x469789).
	else if (warhead->IsAirstrike) {
		if (Payback != NULL && TarCom != NULL && TarCom->Is_Techno()) {
			Payback->Call_Airstrike(TarCom);
		}
	}

	else if (direct_rocks) {
		Direct_Rock();
	}

	// A bomb disarming warhead removes the target's bomb (BombClass::Disarm, 0x4389B0).
	else if (warhead->IsBombDisarm) {
		TechnoClass * target = dynamic_cast<TechnoClass *>(TarCom);
		// A bomb planted by a weapon with IvanBomb.Detachable=no stays on.
		bool const detachable = target != NULL && (target->BombWeapon == NULL || target->BombWeapon->IvanDetachable != 0);
		if (AutoTest_Active() && target != NULL) {
			DebugString("AUTOTEST bomb on %s: defusing %s at frame %d\n", target->TClass->Name(), detachable ? "removes it" : "fails", Frame);
		}
		if (detachable) {
			target->Disarm_Bomb();
		}
	}

	/*
	 * A disguise warhead makes a CanDisguise firer look like the soldier it hit, in that
	 * soldier's house colors (TechnoClass::DisguiseAs, 0x70E280).
	 */
	else if (warhead->IsMakesDisguise) {
		InfantryClass const * target = dynamic_cast<InfantryClass const *>(TarCom);
		if (Payback != NULL && Payback->TClass->IsCanDisguise && target != NULL && target != Payback) {
			// A disguised soldier passes on the look it shows, so a spy that copies a spy wears the default soldier.
			if (target->DisguiseType != NULL) {
				Payback->DisguiseType = target->DisguiseType;
				Payback->DisguiseHouse = target->DisguiseHouse;
			} else {
				Payback->DisguiseType = target->Class;
				Payback->DisguiseHouse = target->House;
			}
			Payback->TechnoState->DisguiseFrame = Frame;
			Payback->Mark(MARK_CHANGE);
		}
	}

	else if (warhead->IsNukeMaker) {
		Nuke_Maker();
	}

	else if (warhead->Is_EM_Pulse()) {
		new EMPulseClass(coord.As_Cell(), warhead->SpreadFactor, Strength, Payback);
	}

	else if (warhead->IsWebby) {
		Web(coord);
	}

	else {
		return false;
	}

	return true;
}


/// <summary>
/// Tips the unit this DirectRocker shot struck, toward a point 10 leptons from the unit in the firer's direction, with
/// a force of the damage times [AudioVisual] DirectRockingCoefficient divided by 100, capped at 4, and links the firer
/// and the unit to each other (BulletClass::Detonate, 0x46978E to 0x4699BF; DirectRockerLinkedUnit, 0x4699AD). An
/// owner-less shot or a unit under an Iron Curtain is not rocked.
/// </summary>
void BulletClass::Direct_Rock(void)
{
	TechnoClass * target = dynamic_cast<TechnoClass *>(TarCom);
	if (Payback != NULL && target != NULL && !target->Is_Iron_Curtained()) {
		Coord const target_coord = target->PositionCoord;
		TPoint3D<float> toward((float)(Payback->PositionCoord.X - target_coord.X), (float)(Payback->PositionCoord.Y - target_coord.Y), (float)(Payback->PositionCoord.Z - target_coord.Z));
		toward = toward.Normalize() * 10;
		Coord rock_coord = target_coord;
		rock_coord += Coord(toward.X, toward.Y, toward.Z);
		// Strength stands for gamemd's (DamageMultiplier * Health) >> 8, which equals Strength while the multiplier is 256.
		double const force = std::min((double)Strength * Rule->DirectRockingCoefficient / 100.0, 4.0);
		target->Rock(rock_coord, (float)force, true);

		// A building firer is not linked, because the link field is typed FootClass; gamemd links any firer.
		if (Payback->Is_Foot()) {
			FootClass * victim = (FootClass *)target;
			FootClass * firer = (FootClass *)Payback;
			Set_Ref(victim, victim->DirectRockerLinkedUnit, firer);
			Set_Ref(firer, firer->DirectRockerLinkedUnit, victim);
		}
	}
}


/// <summary>
/// Webs every cell within the warhead's WebRadius of this projectile's cell: each gets the warhead's particle, and
/// every live object on the ground there takes the warhead with no damage.
/// </summary>
/// <param name="coord">The location that the projectile detonates at; it decides which layer of a bridge cell is webbed.</param>
void BulletClass::Web(Coord const & coord)
{
	int radius = Warhead->WebRadius;
	int radius_squared = radius * radius;
	Cell center = Center_Coord().As_Cell();
	int max_height = 3 * LEVEL_LEPTON_H;

	for (int y = -radius; y <= radius; y++) {
		for (int x = -radius; x <= radius; x++) {
			if (y * y + x * x > radius_squared) {
				continue;
			}
			CellClass * cellptr = &Map[center + Cell(x, y)];
			Coord particle_coord = cellptr->Cell_Coord();
			ObjectClass * occupier = NULL;
			if (abs(particle_coord.Z - coord.Z) < max_height) {
				occupier = cellptr->Cell_Occupier();
			} else {
				particle_coord = cellptr->As_Coord();
				occupier = cellptr->Cell_Occupier(true);
			}
			ParticleSystemClass * psys = new ParticleSystemClass(Warhead->Particle, particle_coord);
			psys->Spawn_Held_Particle(particle_coord, particle_coord);
			while (occupier != NULL) {
				ObjectClass * next = occupier->Next;
				if (occupier->IsActive && occupier->IsDown && occupier->Strength > 0) {
					int damage = 0;
					occupier->Take_Damage(damage, 0, Warhead);
				}
				occupier = next;
			}
		}
	}
}


/// <summary>
/// The velocity of a bomblet sent straight down (pitch DIR_S) with a random heading, at a tenth of the weapon's speed
/// (BulletClass::Detonate, 0x469FA0 and 0x46A172).
/// </summary>
static TVelocity3D<double> Random_Bomblet_Velocity(WeaponTypeClass const * weapon)
{
	return(TVelocity3D<double>(DirType((Dir256)Random_Pick(DIR_MIN, DIR_NE)), DirType(DIR_S), weapon->MaxSpeed / 10));
}


/// <summary>
/// Fires the AirburstWeapon once at each of nine cells, the eight neighbours of the cell this projectile burst over
/// from north clockwise and then that cell, each bomblet launched at a speed of 50 without a lighting flash
/// (BulletClass::Detonate, 0x4690B0). Cells outside the map are skipped. With AirburstSpread (Ares) it fires at every
/// cell within the spread of that cell, or of its original target with AroundTarget=yes.
/// </summary>
namespace {

// Where a bomblet aimed at the target starts: the projectile's position, or for an Airburst=yes projectile with
// Airburst.TargetAsSource the target's centre, then moved a random distance between AirburstWeapon.SourceScatterMin
// and .SourceScatterMax in a random direction (Phobos).
Coord Bomblet_Source(BulletTypeClass const * type, Coord const & position, AbstractClass const * target)
{
	Coord source = position;
	if (type->IsAirburst && type->IsAirburstTargetAsSource) {
		source = target->Center_Coord();
		if (PhobosRules::Set_Or(type->AirburstTargetAsSourceSkipHeight, Rule->IsAirburstTargetAsSourceSkipHeight)) {
			source.Z = position.Z;
		}
	}
	int const low = type->AirburstWeaponSourceScatterMin;
	int const high = type->AirburstWeaponSourceScatterMax;
	if (low > 0 || high > 0) {
		source = Coord_Scatter(source, Random_Pick(std::min(low, high), std::max(low, high)), false);
	}
	return(source);
}


// The damage a bomblet of the AirburstWeapon carries: its Damage, times the firer's firepower with
// AirburstWeapon.ApplyFirepowerMult (Phobos).
int Bomblet_Damage(BulletTypeClass const * type, WeaponTypeClass const * weapon, TechnoClass const * firer)
{
	if (firer != NULL && PhobosRules::Set_Or(type->AirburstWeaponApplyFirepowerMult, Rule->IsAirburstWeaponApplyFirepowerMult)) {
		return((int)(weapon->Attack * Firer_Damage_Multiplier(firer)));
	}
	return(weapon->Attack);
}


// Whether the object is a LegalTarget whose armor, or active shield, the weapon's warhead harms.
bool Can_Be_Harmed(WeaponTypeClass const * weapon, TechnoClass const * techno)
{
	WarheadTypeClass const * const warhead = weapon->WarheadPtr;
	return(techno->TClass->IsLegalTarget && warhead != NULL && warhead->Versus(techno->Targeting_Armor(warhead)) != 0.0);
}


// Whether Splits.UseWeaponTargeting lets a bomblet of the weapon pick the object (Phobos): a LegalTarget object whose
// armor the warhead harms, one the projectile can reach in the air or on the ground, and one the weapon's CanTarget,
// CanTargetHouses and attached effect requirements allow.
bool Split_Target_Allowed(WeaponTypeClass const * weapon, TechnoClass const * firer, TechnoClass const * techno)
{
	if (!Can_Be_Harmed(weapon, techno)) {
		return(false);
	}
	if (weapon->Bullet != NULL && (techno->In_Air() ? !weapon->Bullet->IsAntiAircraft : weapon->Bullet->IsAntiAircraft && weapon->Bullet->Keys.IsAntiAirOnly)) {
		return(false);
	}
	return(firer == NULL || weapon->Allows_Target(firer, techno));
}


// The offsets Airburst.UseCluster keeps: Cluster of them, counted from the centre out, picked evenly or with
// Airburst.RandomClusters at random, each cell once until every cell has been picked (Phobos).
std::vector<std::pair<int, int>> Cluster_Offsets(BulletTypeClass const * type, std::vector<std::pair<int, int>> const & offsets)
{
	std::vector<std::pair<int, int>> const ordered = ProjectileRules::Centre_Out(offsets);
	int const count = (int)ordered.size();
	std::vector<std::pair<int, int>> picked;
	if (type->IsAirburstRandomClusters) {
		std::vector<bool> used(ordered.size(), false);
		while (count > 0 && (int)picked.size() < type->Cluster) {
			int const index = Random_Pick(0, count - 1);
			if ((int)picked.size() >= count || !used[index]) {
				used[index] = true;
				picked.push_back(ordered[index]);
			}
		}
	} else {
		for (int index : ProjectileRules::Airburst_Even_Picks(count, type->Cluster)) {
			picked.push_back(ordered[index]);
		}
	}
	return(picked);
}

}


// Fires one bomblet of the AirburstWeapon at the target. It starts straight down, at a tenth of the weapon's speed, unless
// one of the AirburstWeapon keys of Phobos gives it another start.
void BulletClass::Fire_Bomblet(AbstractClass * target, int number, bool is_stock)
{
	WeaponTypeClass * const weapon = Class->AirburstWeapon;
	LooseShot shot;
	shot.Weapon = weapon;
	shot.Target = target;
	shot.Firer = Payback;
	shot.House = Payback != NULL ? Payback->House : CreditedHouse;
	shot.Damage = Bomblet_Damage(Class, weapon, Payback);
	shot.Speed = is_stock ? 50 : (int)weapon->MaxSpeed;
	shot.IsBright = !is_stock && weapon->IsBright;
	shot.IsHeadToTarget = Class->Keys.AirburstHeadToTarget.value_or(Rule->ProjectileDefault.IsAirburstHeadToTarget);
	shot.HasMuzzleEffects = Class->Keys.AirburstUseFiringEffects.value_or(Rule->ProjectileDefault.IsAirburstUseFiringEffects);

	int const segments = Class->Keys.AirburstRadialFireSegments;
	if (segments > 0) {
		// The middle of the fan points from here to what this projectile was aimed at.
		Coord const goal = TarCom != NULL && Class->AroundTarget != 0 ? Aim_Coord(*TarCom) : Center_Coord();
		shot.Segments = segments;
		shot.Segment = number % segments;
		shot.Direction = -::Direction(Center_Coord(), goal).As_Radian32();
	}
	if (!shot.IsHeadToTarget && segments <= 0) {
		shot.Launch = Random_Bomblet_Velocity(weapon);
	}
	shot.Source = Bomblet_Source(Class, PositionCoord, target);
	shot.Fire();
}


// Fires the ReturnWeapon back at the firer from where this projectile burst (Phobos).
void BulletClass::Fire_Return_Weapon(void)
{
	LooseShot shot;
	shot.Weapon = Class->Keys.ReturnWeapon;
	if (shot.Weapon->Bullet == NULL) {
		return;
	}
	shot.Target = Payback;
	shot.Firer = Payback;
	shot.House = Payback->House;
	shot.Damage = shot.Weapon->Attack;
	if (Class->Keys.ReturnWeaponApplyFirepowerMult.value_or(Rule->ProjectileDefault.IsReturnWeaponApplyFirepowerMult)) {
		shot.Damage = (int)(shot.Damage * Firer_Damage_Multiplier(Payback));
	}
	shot.Speed = shot.Weapon->MaxSpeed;
	shot.IsBright = shot.Weapon->IsBright;
	shot.IsHeadToTarget = true;
	shot.Source = PositionCoord;
	shot.Fire();
}


void BulletClass::Airburst(void)
{
	WeaponTypeClass * weapon = Class->AirburstWeapon;
	if (weapon == NULL || weapon->Bullet == NULL) {
		DebugString("Bullet %s: its airburst weapon %s has no projectile.\n", Class->Name(), weapon != NULL ? weapon->Name() : "<none>");
	} else {
		bool const stock = Class->AirburstSpread < 0;
		Cell center = Center_Coord().As_Cell();
		if (!stock && TarCom != NULL && Class->AroundTarget == 1) {
			center = TarCom->As_Coord().As_Cell();
		}
		auto offsets = stock ? ProjectileRules::Airburst_Stock_Offsets() : ProjectileRules::Airburst_Offsets((double)Class->AirburstSpread / CELL_LEPTON_W);
		if (PhobosRules::Set_Or(Class->AirburstUseCluster, Rule->IsAirburstUseCluster)) {
			offsets = Cluster_Offsets(Class, offsets);
		}
		int number = 0;
		AUTOTEST_LOG("airburst %s over %d,%d aimed at %d,%d around %d,%d: %d cells\n", Class->Name(), Center_Coord().As_Cell().X, Center_Coord().As_Cell().Y,
			TarCom != NULL ? TarCom->As_Coord().As_Cell().X : -1, TarCom != NULL ? TarCom->As_Coord().As_Cell().Y : -1, center.X, center.Y, (int)offsets.size());
		for (auto const & offset : offsets) {
			Cell const cell(center.X + offset.first, center.Y + offset.second);
			if (!Map.In_Radar(cell)) {
				continue;
			}
			Fire_Bomblet(&Map[cell], number++, stock);
		}
	}
}


/// <summary>
/// Splits this projectile into Cluster bomblets of its AirburstWeapon. Each goes to the target, or, when there is none
/// or the RetargetAccuracy roll fails, to a locked object within five cells or a random cell within three; the firer is
/// left out with RetargetSelf=no and picked again unless a RetargetSelf.Probability roll keeps it (Phobos). Each
/// bomblet carries the AirburstWeapon's own Damage, Speed and Bright, which Ares uses in place of Tiberian Sun's
/// ten times the Damage, fixed speed and no flash (Ares manual, Splits).
/// </summary>
void BulletClass::Split(void)
{
	DynamicVectorClass<AbstractClass *> targets;

	Coord split_coord = PositionCoord;
	Cell split_cell = Center_Coord().As_Cell();

	// The bomblets look for targets around the original target unless AroundTarget=no puts the search where the projectile burst.
	if (TarCom != NULL && Class->AroundTarget != 0) {
		ObjectClass * object = TarCom->As_ObjectClass();
		if (object != NULL) {
			split_coord = object->PositionCoord;
			split_cell = object->Center_Coord().As_Cell();
		}
	}

	if (AutoTest_Active()) {
		DebugString("AUTOTEST split %s over %d,%d searches around %d,%d\n", Class->Name(), Center_Coord().As_Cell().X, Center_Coord().As_Cell().Y, split_cell.X, split_cell.Y);
	}

	bool const cylindrical = PhobosRules::Set_Or(Class->SplitsTargetingDistanceCylindrical, Rule->IsSplitsTargetingDistanceCylindrical);
	bool const repeat = PhobosRules::Set_Or(Class->SplitsAllowRepeatTargets, Rule->IsSplitsAllowRepeatTargets);
	WeaponTypeClass const * const filter = PhobosRules::Set_Or(Class->SplitsUseWeaponTargeting, Rule->IsSplitsUseWeaponTargeting) ? Class->AirburstWeapon : NULL;

	int i;
	for (i = 0; i < Technos.Count(); i++) {
		TechnoClass * tptr = Technos[i];
		if (tptr->IsLocked && tptr->IsDown && tptr->Strength > 0 && (Class->IsRetargetSelf || tptr != Payback)) {
			Coord at = tptr->PositionCoord;
			if (cylindrical) {
				at.Z = split_coord.Z;
			}
			if (split_coord.Gamemd_Distance_To(at) < Class->SplitsTargetingDistance && (filter == NULL || Split_Target_Allowed(filter, Payback, tptr))) {
				targets.Add(tptr);
			}
		}
	}

	int const range = Class->SplitsTargetCellRange;
	if (range >= 0 && (!repeat || targets.Count() == 0)) {
		while (targets.Count() < Class->Cluster) {
			Cell newcell = split_cell;
			newcell.X += Random_Pick(-range, range);
			newcell.Y += Random_Pick(-range, range);
			targets.Add(&Map[newcell]);
		}
	}

	// Splits.AllowRepeatTargets cycles through the targets from a random one instead of using each once (Phobos).
	int cycled = repeat && targets.Count() > 0 ? Random_Pick(0, targets.Count() - 1) : 0;
	int number = 0;

	for (i = 0; i < Class->Cluster; i++) {
		AbstractClass * target = TarCom;
		if (target == NULL || Random_Double(0.0, 1.0) > Class->RetargetAccuracy) {
			if (targets.Count() == 0) {
				continue;
			}
			int entry = repeat ? cycled : Random_Pick(0, targets.Count() - 1);
			target = targets[entry];
			if (target == Payback && Random_Double(0.0, 1.0) > Class->RetargetSelfProbability) {
				if (repeat) {
					cycled = (cycled + 1) % targets.Count();
					entry = cycled;
				} else {
					entry = Random_Pick(0, targets.Count() - 1);
				}
				target = targets[entry];
			}
			if (repeat) {
				cycled = (cycled + 1) % targets.Count();
			} else {
				targets.Delete_Index(entry);
			}
		}

		WeaponTypeClass * weapon = Class->AirburstWeapon;
		if (weapon == NULL || weapon->Bullet == NULL) {
			DebugString("Bullet %s: its airburst weapon %s has no projectile.\n", Class->Name(), weapon != NULL ? weapon->Name() : "<none>");
			break;
		}

		if (target != NULL) {
			if (AutoTest_Active()) {
				TechnoClass const * const techno = target->As_TechnoClass();
				DebugString("AUTOTEST split bomblet at %s%s\n", techno != NULL ? techno->TClass->Name() : "a cell", techno != NULL && techno == Payback ? " (the firer)" : "");
			}
			Fire_Bomblet(target, number++, false);
		}
	}
}


/// <summary>
/// Lists the members this projectile carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void BulletClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	stream.Serialize(Class);
	stream.Serialize(Payback);
	stream.Serialize(SourceCoord);
	stream.Serialize(LastCell);
	stream.Serialize(Weapon);
	stream.Serialize(NextAnim);
	stream.Serialize(SpawnNextAnim);
	stream.Serialize(FirerHouse);
	stream.Serialize(NukeSuper);
	stream.Serialize(IsInaccurate);
	stream.Serialize(Fuse);
	stream.Serialize(IsBright);
	stream.Serialize(Velocity);
	stream.Serialize(TargetCoord);
	stream.Serialize(field_A4);
	stream.Serialize(IsLaunching);
	stream.Serialize(CourseLockCounter);
	stream.Serialize(TarCom);
	stream.Serialize(MaxSpeed);
	stream.Serialize(ClosureSamples);
	stream.Serialize(SmoothedClosure);
	stream.Serialize(Warhead);
	stream.Serialize(AnimFrame);
	stream.Serialize(AnimRate);
	stream.Serialize(AttachedSystem);
	stream.Serialize(InterceptorType);
	stream.Serialize(InterceptFlags);
	stream.Serialize(IsDetonateOnIntercept);
	stream.Serialize(InterceptStrength);
	if (stream.Revision() >= PHOBOS_KEYS_REVISION) {
		stream.Serialize(CreditedHouse);
		stream.Serialize(ParachuteFall);
		TrajectoryClass::Serialize_For(*this, stream);
	}
}


/// <summary>
/// Can this projectile steer toward its target?
/// The flight logic calls this routine to decide whether the projectile should be turned
/// toward its target each game frame or simply left to follow its launch trajectory.
/// </summary>
/// <returns>bool; Is this projectile a homing type?</returns>
bool BulletClass::Is_Homing(void) const
{
	if (Class->ROT > 0) {
		return(true);
	}
	return(false);
}


/// <summary>
/// Creates a projectile and fills in the data for the shot.
/// The projectile is inert until it is unlimboed with a starting position and velocity.
/// </summary>
/// <param name="payback">The object that fired the shot. It receives credit for any kill.</param>
/// <param name="strength">The damage the projectile will inflict when it detonates.</param>
/// <param name="bright">Should the impact throw off a lighting flash?</param>
/// <returns>Returns with a pointer to the projectile created, or NULL if one could not be
/// made, as when no projectile type is given.</returns>
BulletClass * Create_Bullet(BulletTypeClass const *type, AbstractClass *target, TechnoClass *payback, int strength, WarheadTypeClass const *warhead, int max_speed, bool bright)
{
	if (type == NULL) {
		return(NULL);
	}
	BulletClass * bullet = new BulletClass;
	bullet->Set_Bullet_Data(type, target, payback, strength, warhead, max_speed, bright);
	return(bullet);
}


/// <summary>
/// Draws the voxel model for this projectile.
/// This routine poses every layer of the model, renders it through the voxel draw system,
/// and then blits the result to the logical surface in the projectile's own color scheme.
/// </summary>
/// <param name="voxeldata">The voxel and motion libraries to draw the projectile with.</param>
/// <param name="cliprect">The clipping rectangle to draw within.</param>
/// <param name="frame">The motion library frame to pose the model with.</param>
void BulletClass::Draw_Voxel(VoxelDataStruct const & voxeldata, Matrix3D const & transform, Point2D const & drawpoint, Rect const & cliprect, int frame, ShapeFlags_Type flags, int brightness) const
{
	VoxelLibrary * voxlib = voxeldata.VoxLib;
	MotionLibrary * motlib = voxeldata.MotLib;

	VoxelDrawSystem::Precalculate_Light(voxlib, 0, 0, transform, VoxelLightSource, (float)Rule->VoxelShadeScale);
	VoxelDrawSystem::Reset();

	for (unsigned int i = 0; i < voxlib->Get_Layer_Count(); i++) {
		Matrix3D matrix;
		/// Without a motion library the matrix is left uninitialized and used as it stands.
		if (motlib != NULL) {
			Matrix3D hva_transform = motlib->Get_Layer_Matrix(i, frame);
			matrix = transform * hva_transform;
		}
		VoxelDrawSystem::Prep_For_Object(voxlib, i, 0, VoxelCameraMatrix * matrix);
	}

	SurfaceRegion region = GpuDraw_Render_Prepared();
	flags = ShapeFlags_Type(flags & ~SHAPE_REMAP);
	// A type without a Color takes the scheme that AnimRemapDefaultColorScheme of Phobos names.
	int const scheme = Class->Color != 0 ? (int)Class->Color : PhobosGeneralKeys::Scheme_Index(Rule->PhobosGeneral.AnimRemapScheme.c_str(), true, 0);
	Blit_Block(*LogicalSurface, *ColorSchemes[scheme]->Converter, *VoxelDrawSystem::Get_Surface(), region.Bounds, region.Point + drawpoint, cliprect, NULL, ColorSchemes[scheme]->Converter->Blitter_From_Flags(ShapeFlags_Type(flags)), 0, ZGRAD_90DEG, brightness);
	GpuDraw_Voxel_End();
}


/// <summary>
/// Fetches the run time type of this object.
/// </summary>
RTTIType BulletClass::Fetch_RTTI(void) const
{
	return(RTTI_BULLET);
}


ClassID BulletClass::Class_ID(void) const
{
	return(ClassID_BulletClass);
}


/// <summary>
/// Assigns a new target for this projectile.
/// This routine is used when the launcher wants the projectile to chase something other than
/// what it was originally fired at. Only homing projectiles will act on the change.
/// </summary>
void BulletClass::Assign_Target(AbstractClass * target)
{
	Sync_Record_Target(*this, target, (uintptr_t)_ReturnAddress());
	Set_Ref(this, TarCom, target);
}


/// <summary>
/// Fetches the type class object for this projectile.
/// </summary>
/// <returns>Returns with a pointer to the bullet type this projectile was created from.</returns>
ObjectTypeClass const * BulletClass::Class_Of(void) const
{
	return((ObjectTypeClass const *)Class);
}


/// <summary>
/// Starts the build-up of a nuclear blast, as BulletClass::Update (0x4666E0) does when a projectile
/// with the warhead named NUKE goes off. The map flashes, and the projectile settles on the ground and plays NUKEBALL, or
/// the warhead's PreImpactAnim, where it is; the blast itself goes off when that animation ends.
/// </summary>
/// <returns>bool; Is the projectile waiting for the animation? False when there is no NUKEBALL animation, so the blast goes off at once.</returns>
bool BulletClass::Start_Nuke_Blast(void)
{
	int const floor = Map.Get_Height_GL(PositionCoord);
	if (PositionCoord.Z < floor) {
		Coord settled = PositionCoord;
		settled.Z = floor;
		PositionCoord = settled;
	}

	NukeFlashClass::Start(NukeSuper >= 0 && NukeSuper < SuperWeaponTypes.Count() ? SuperWeaponTypes[NukeSuper] : nullptr, Warhead->Nuke_Flash_Duration());

	ShapeFlags_Type const flags = ShapeFlags_Type(SHAPE_ZGRAD|SHAPE_WIN_REL|SHAPE_CENTER);
	AnimClass * const nukeball = Warhead->PreImpactAnim != NULL
		? new AnimClass(Warhead->PreImpactAnim, PositionCoord, 0, 1, flags, Get_Explosion_Z(PositionCoord))
		: Spawn_Named_Anim("NUKEBALL", PositionCoord, 0, Get_Explosion_Z(PositionCoord), flags);
	if (nukeball == NULL) {
		return(false);
	}
	NextAnim = AnimClass::Held(nukeball, this);
	SpawnNextAnim = true;
	AUTOTEST_LOG("nuke blast builds up at frame %d\n", Frame);
	return(true);
}


/// <summary>
/// Plays the warhead's PreImpactAnim where the projectile hit; the blast goes off when it ends (Ares).
/// </summary>
/// <returns>bool; Is the projectile waiting for the animation?</returns>
bool BulletClass::Start_Pre_Impact_Anim(void)
{
	NextAnim = AnimClass::Held(new AnimClass(Warhead->PreImpactAnim, PositionCoord, 0, 1, ShapeFlags_Type(SHAPE_ZGRAD|SHAPE_WIN_REL|SHAPE_CENTER), Get_Explosion_Z(PositionCoord)), this);
	SpawnNextAnim = true;
	if (AutoTest_Active()) {
		DebugString("AUTOTEST pre-impact %s plays %s at frame %d\n", Warhead->Name(), Warhead->PreImpactAnim->Name(), Frame);
	}
	return(true);
}


/// <summary>
/// Drops the launching super weapon's Nuke.Payload, or the NukePayload weapon, on this projectile's target, as
/// BulletClass::NukeMaker (0x46B310) does. The payload starts DetonationAltitude leptons
/// (this projectile's) above the target's cell and falls straight down.
/// </summary>
void BulletClass::Nuke_Maker(void)
{
	if (TarCom == NULL) {
		return;
	}
	SuperWeaponKeys const * const keys = NukeSuper >= 0 && NukeSuper < SuperWeaponTypes.Count() ? &SuperWeaponTypes[NukeSuper]->Keys : NULL;
	WeaponTypeClass const * weapon = keys != NULL && keys->NukePayload != NULL ? keys->NukePayload : WeaponTypeClass::Find_Declared("NukePayload");
	if (weapon == NULL || weapon->Bullet == NULL) {
		return;
	}

	Coord coord = Map[TarCom->Center_Coord()].Center_Coord();
	coord.Z += Class->DetonationAltitude;

	int const strike_damage = keys != NULL ? keys->Payload_Damage(*weapon) : weapon->Attack;
	WarheadTypeClass const * strike_warhead = keys != NULL ? keys->Payload_Warhead(*weapon) : weapon->WarheadPtr;
	BulletClass * bullet = Create_Bullet(weapon->Bullet, TarCom, Payback, strike_damage, strike_warhead, weapon->MaxSpeed, true);
	if (bullet != NULL) {
		// The payload keeps its weapon, so its blast leaves the weapon's RadLevel behind (0x46B310).
		bullet->Weapon = weapon;
		bullet->NukeSuper = NukeSuper;
		AUTOTEST_LOG("nuke payload released at frame %d from height %d\n", Frame, coord.Z);
		if (!bullet->Unlimbo(coord, TVelocity3D<double>(0.0, 0.0, -1.0))) {
			delete bullet;
		}
	}
}


/// <summary>
/// Throws this projectile's ShrapnelWeapon from where it hits (BulletClass::Shrapnel, 0x46A310).
/// Nothing is thrown unless something other than a structure stands in the cell it hits, or Shrapnel.AffectsGround or
/// Shrapnel.AffectsBuildings (Phobos) allows an empty cell or a structure. The cells
/// around the impact cell are searched in CellSpreadTable order, from ring 1 out to the shrapnel weapon's
/// range (the impact cell is not searched), and each techno found that is neither the firer nor an ally of
/// the firer's house takes a piece. A piece the search does not place lands on a random cell within two
/// cells of the impact cell; a random cell off the map gets none. A ShrapnelCount of zero sends a piece at
/// every such techno in range and no random pieces. A negative ShrapnelCount gives |ShrapnelCount| minus the
/// firer's distance from the impact in whole cells, or three pieces when there is no firer, and throws
/// nothing when that is below one.
/// </summary>
void BulletClass::Shrapnel(void)
{
	WeaponTypeClass * weapon = Class->ShrapnelWeapon;
	if (weapon == NULL || weapon->Bullet == NULL) {
		return;
	}

	Coord const from = Center_Coord();
	int count = Class->ShrapnelCount;
	if (count < 0) {
		count = 3;
		if (Payback != NULL) {
			count = -Class->ShrapnelCount - (Payback->Get_Coord() - from).Gamemd_Length() / CELL_LEPTON;
		}
		if (count < 1) {
			return;
		}
	}

	// A cell with no object, or a structure, throws shrapnel only with Shrapnel.AffectsGround or Shrapnel.AffectsBuildings
	// (Phobos). The structure struck is then left out of the pieces' targets.
	Cell const center = Get_Cell();
	ObjectClass const * occupier = Map[center].Cell_Occupier();
	ObjectClass const * struck_building = NULL;
	if (occupier == NULL) {
		if (!PhobosRules::Set_Or(Class->ShrapnelAffectsGround, Rule->IsShrapnelAffectsGround)) {
			return;
		}
	} else if (occupier->RTTI == RTTI_BUILDING) {
		if (!PhobosRules::Set_Or(Class->ShrapnelAffectsBuildings, Rule->IsShrapnelAffectsBuildings)) {
			return;
		}
		struck_building = occupier;
	}

	/*
	 * Uses BulletClass access to EBoltClass and Payback, so it must stay in this member function.
	 */
	auto throw_piece = [this, weapon, from](AbstractClass * target, Coord const & to) {
		BulletClass * piece = Create_Bullet(weapon->Bullet, target, Payback, weapon->Attack, weapon->WarheadPtr, weapon->MaxSpeed, weapon->IsBright);
		if (piece == NULL) return;
		piece->Weapon = weapon;
		TVelocity3D<double> velocity;
		velocity.Set(0.0, 0.0, 0.0);
		velocity.Set_Yaw(DirType(Gamemd_Atan2((double)-(to.Y - from.Y), (double)(to.X - from.X))));
		velocity.Set_Speed((double)std::max<int>(weapon->MaxSpeed, 1));
		velocity.Set_Pitch(DirType(0.785398));
		if (!piece->Unlimbo(from, velocity)) {
			delete piece;
			return;
		}
		if (Payback != NULL && weapon->IsElectricBolt) {
			EBoltClass::Fire_For_Weapon(weapon, from, to, 0);
		}
		if (Payback != NULL && weapon->IsLaser) {
			LaserDrawClass * beam = new LaserDrawClass(from, to, weapon->Keys.LaserZAdjust.value_or(Rule->WeaponDefault.LaserZAdjust), weapon->LaserInnerColor, weapon->LaserOuterColor, weapon->LaserOuterSpread, weapon->LaserDuration, false, false, 1.0, 0.0);
			beam->EmissiveStrength = weapon->EmissiveStrength;
			beam->Follow_Objects(NULL, target, 0, *weapon);
		}
	};

	bool const uses_targeting = Class->Keys.ShrapnelUseWeaponTargeting.value_or(Rule->ProjectileDefault.IsShrapnelUseWeaponTargeting);
	bool const spares_hit = Class->Keys.ShrapnelIgnoreHitBuildings.value_or(Rule->ProjectileDefault.IsShrapnelIgnoreHitBuildings);
	std::vector<TechnoClass const *> hit_buildings;

	int const range = weapon->Range / CELL_LEPTON;
	int fired = 0;
	if (Payback != NULL) {
		for (int index = Cell_Spread_Count(0); index < Cell_Spread_Count(range) && (count == 0 || fired < count); index++) {
			Cell const cell = center + Cell_Spread_Offset(index);
			if (!Map.In_Radar(cell)) continue;
			TechnoClass * target = Map[cell].Cell_Techno();
			if (target == NULL || target == Payback || target == struck_building) continue;
			// Shrapnel.UseWeaponTargeting leaves allies to the weapon's own rules (Phobos).
			if (uses_targeting ? !Can_Be_Harmed(weapon, target) : Payback->House->Is_Ally(target->House)) continue;
			if (spares_hit && target->RTTI == RTTI_BUILDING && std::find(hit_buildings.begin(), hit_buildings.end(), target) != hit_buildings.end()) continue;
			// The shrapnel weapon's CanTarget, CanTargetHouses and attached effect requirements pass over an object (Phobos).
			if (!weapon->Allows_Target(Payback, target)) continue;

			DebugString("Shrapnel: %s throws %s at %s on %d,%d\n", Class->Name(), weapon->Name(), target->TClass->Name(), cell.X, cell.Y);
			throw_piece(target, target->Center_Coord());
			fired++;
			if (spares_hit && target->RTTI == RTTI_BUILDING) {
				hit_buildings.push_back(target);
			}
		}
	}

	for (; fired < count; fired++) {
		int const dx = Random_Pick(-2, 2);
		int const dy = Random_Pick(-2, 2);
		Cell const cell = center + Cell(dx, dy);
		if (Map.In_Radar(cell)) {
			throw_piece(&Map[cell], Map[cell].Center_Coord());
		}
	}
}
