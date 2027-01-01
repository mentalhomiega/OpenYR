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

/* $Header: /CounterStrike/INFANTRY.CPP 2     3/03/97 10:35p Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : INFANTRY.CPP                                                 *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : August 15, 1994                                              *
 *                                                                                             *
 *                  Last Update : October 28, 1996 [JLB]                                       *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   InfantryClass::AI -- Handles the infantry non-graphic related AI processing.              *
 *   InfantryClass::Active_Click_With -- Handles action when clicking with infantry soldier.   *
 *   InfantryClass::Assign_Destination -- Gives the infantry a movement destination.           *
 *   InfantryClass::Assign_Target -- Gives the infantry a combat target.                       *
 *   InfantryClass::Can_Enter_Cell -- Determines if the infantry can enter the cell specified. *
 *   InfantryClass::Can_Fire -- Can the infantry fire its weapon?                              *
 *   InfantryClass::Class_Of -- Returns the class reference for this object.                   *
 *   InfantryClass::Clear_Occupy_Bit -- Clears occupy bit and given cell                       *
 *   InfantryClass::Debug_Dump -- Displays debug information about infantry unit.              *
 *   InfantryClass::Detach -- Removes the specified target from targeting computer.            *
 *   InfantryClass::Do_Action -- Launches the infantry into an animation sequence.             *
 *   InfantryClass::Doing_AI -- Handles the animation AI processing.                           *
 *   InfantryClass::Draw_It -- Draws a unit object.                                            *
 *   InfantryClass::Edge_Of_World_AI -- Detects when infantry has left the map.                *
 *   InfantryClass::Enter_Idle_Mode -- The infantry unit enters idle mode by this routine.     *
 *   InfantryClass::Fear_AI -- Process any fear related affects on this infantry.              *
 *   InfantryClass::Fire_At -- Fires projectile from infantry unit.                            *
 *   InfantryClass::Firing_AI -- Handles firing and combat AI for the infantry.                *
 *   InfantryClass::Full_Name -- Fetches the full name of the infantry unit.                   *
 *   InfantryClass::Get_Image_Data -- Fetches the image data for this infantry unit.           *
 *   InfantryClass::Greatest_Threat -- Determines greatest threat (target) for infantry unit.  *
 *   InfantryClass::InfantryClass -- The constructor for infantry objects.                     *
 *   InfantryClass::Init -- Initialize the infantry object system.                             *
 *   InfantryClass::Is_Ready_To_Random_Anima -- Checks to see if it is ready to perform an idle*
 *   InfantryClass::Limbo -- Performs cleanup operations needed when limboing.                 *
 *   InfantryClass::Mission_Attack -- Intercept attack mission for special handling.           *
 *   InfantryClass::Movement_AI -- This routine handles all infantry movement logic.           *
 *   InfantryClass::Overlap_List -- The list of cells that the infantry overlaps, but doesn't o*
 *   InfantryClass::Paradrop -- Handles paradropping infantry.                                 *
 *   InfantryClass::Per_Cell_Process -- Handles special operations that occur once per cell.   *
 *   InfantryClass::Random_Animate -- Randomly animate the infantry (maybe)                    *
 *   InfantryClass::Read_INI -- Reads units from scenario INI file.                            *
 *   InfantryClass::Response_Attack -- Plays infantry audio response to attack order.          *
 *   InfantryClass::Response_Move -- Plays infantry response to movement order.                *
 *   InfantryClass::Response_Select -- Plays infantry audio response due to being selected.    *
 *   InfantryClass::Scatter -- Causes the infantry to scatter to nearby cell.                  *
 *   InfantryClass::Set_Occupy_Bit -- Sets the occupy bit cell and bit pos                     *
 *   InfantryClass::Set_Primary_Facing -- Change infantry primary facing -- always and instantl*
 *   InfantryClass::Shape_Number -- Fetch the shape number for this infantry.                  *
 *   InfantryClass::Start_Driver -- Handles giving immediate destination and move orders.      *
 *   InfantryClass::Stop_Driver -- Stops the infantry from moving any further.                 *
 *   InfantryClass::Take_Damage -- Applies damage to the infantry unit.                        *
 *   InfantryClass::Unlimbo -- Unlimbo infantry unit in legal sub-location.                    *
 *   InfantryClass::What_Action -- Determines what action to perform for the cell specified.   *
 *   InfantryClass::What_Action -- Infantry units might be able to capture -- check.           *
 *   InfantryClass::Write_INI -- Store the infantry to the INI database.                       *
 *   InfantryClass::operator delete -- Returns the infantry object back to the free pool       *
 *   InfantryClass::operator new -- Allocates an infantry object from the free pool.           *
 *   InfantryClass::~InfantryClass -- Default destructor for infantry units.                   *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"
#include "mapparse.h"
#include "perfstat.h"

#include "infantry.h"

#include "_bench.h"
#include "_convert.h"
#include "_keyboar.h"
#include "_mixfile.h"
#include "_rtti.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "advancedai/advancedai.h"
#include "aircraft.h"
#include "anim.h"
#include "armortypes.h"
#include "astar.h"
#include "autotest.h"
#include "bench.h"
#include "building.h"
#include "builtype.h"
#include "ccrand.h"
#include "cell.h"
#include "classids.h"
#include "combat.h"
#include "data.h"
#include "damagerules.h"
#include "dbgprint.h"
#include "draw.h"
#include "fly.h"
#include "fog.h"
#include "_rect.h"
#include "goptions.h"
#include "gpudraw.h"
#include "house.h"
#include "houstype.h"
#include "incdec.h"
#include "infatype.h"
#include "radsite.h"
#include "revent.h"
#include "inline.h"
#include "ion.h"
#include "isotype.h"
#include "language/language.h"
#include "lightcon.h"
#include "mixfile.h"
#include "mono.h"
#include "objectkeyrules.h"
#include "phobosinfantry.h"
#include "phobostechno.h"
#include "typeconvert.h"
#include "overlay.h"
#include "overtype.h"
#include "partsys.h"
#include "playerdisplay.h"
#include "renderscene.h"
#include "rules.h"
#include "savestream.h"
#include "scheme.h"
#include "session.h"
#include "slaveman.h"
#include "sun.h"
#include "swizzle.h"
#include "syncrechook.h"
#include "tactical.h"
#include "tag.h"
#include "tagtype.h"
#include "team.h"
#include "terrain.h"
#include "tevent.h"
#include "tiberium.h"
#include "tracker.h"
#include "tube.h"
#include "tube.hh"
#include "unit.h"
#include "vox.h"
#include "warhead.h"
#include "weapon.h"

#include "bench.hh"

#include <algorithm>
#include <cmath>
#include <intrin.h>


int const InfantryClass::HumanShape[32] = {7,7,6,6,6,6,5,5,5,5,4,4,4,4,3,3,3,3,2,2,2,2,1,1,1,1,0,0,0,0,7,7};

char const * const InfantryClass::INI_Name = "Infantry";


/***************************************************************************
**	This is the array of constant data associated with infantry maneuvers. It
**	specifies the frame rate as well as if the animation can be aborted.
*/
// interruptible, mobile, randomstart, rate
DoStruct const InfantryClass::MasterDoControls[DO_COUNT] = {
	{true,	false,	false,	0},	// DO_STAND_READY
	{true,	false,	false,	0},	// DO_STAND_GUARD
	{true,	false,	false,	6},	// DO_PRONE
	{true,	true,	true,	3},	// DO_WALK
	{true,	false,	false,	1},	// DO_FIRE_WEAPON
	{false,	true,	false,	1},	// DO_LIE_DOWN
	{true,	true,	true,	1},	// DO_CRAWL
	{false,	false,	false,	1},	// DO_GET_UP
	{true,	false,	false,	1},	// DO_FIRE_PRONE
	{true,	false,	false,	3},	// DO_IDLE1
	{true,	false,	false,	3},	// DO_IDLE2
	{false,	false,	false,	1},	// DO_GUN_DEATH
	{false,	false,	false,	1},	// DO_EXPLOSION_DEATH
	{false,	false,	false,	1},	// DO_EXPLOSION2_DEATH
	{false,	false,	false,	1},	// DO_GRENADE_DEATH
	{false,	false,	false,	1},	// DO_FIRE_DEATH
	{true,	true,	false,	2},	/// DO_HOVER
	{true,	true,	false,	1},	/// DO_FLY
	{true,	true,	false,	1},	/// DO_TUMBLE
	{true,	true,	false,	1},	/// DO_FIREFLY
	{false,	false,	true,	3},	/// DO_STRUGGLE
	{true,	false,	false,	3},	// DO_TREAD
	{true,	true,	true,	1},	// DO_SWIM
	{true,	false,	false,	3},	// DO_WET_IDLE1
	{true,	false,	false,	3},	// DO_WET_IDLE2
	{false,	false,	false,	1},	// DO_WET_DIE1
	{false,	false,	false,	1},	// DO_WET_DIE2
	{true,	false,	false,	1},	// DO_WET_ATTACK
	{false,	false,	false,	1},	// DO_DEPLOY
	{true,	false,	false,	1},	// DO_DEPLOYED
	{true,	false,	false,	1},	// DO_DEPLOYED_FIRE
	{true,	false,	false,	1},	// DO_DEPLOYED_IDLE
	{false,	false,	false,	1},	// DO_UNDEPLOY
	{false,	false,	false,	3},	// DO_CHEER
	{true,	false,	false,	1},	// DO_PARADROP
	{false,	false,	false,	3},	// DO_AIR_DEATH_START
	{false,	false,	false,	1},	// DO_AIR_DEATH_FALLING
	{false,	false,	false,	3},	// DO_AIR_DEATH_FINISH
	{true,	true,	true,	4},	// DO_PANIC
	{true,	false,	false,	6},	// DO_SHOVEL
	{true,	true,	true,	3},	// DO_CARRY
	{true,	false,	false,	1},	// DO_SECONDARY_FIRE
	{true,	false,	false,	1},	// DO_SECONDARY_PRONE
};


#ifdef _DEBUG
/***********************************************************************************************
 * InfantryClass::Debug_Dump -- Displays debug information about infantry unit.                *
 *                                                                                             *
 *    This routine is used by the debug version to display pertinent information about the     *
 *    infantry unit.                                                                           *
 *                                                                                             *
 * INPUT:   mono  -- The monochrome screen to display the debug information to.                *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/01/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void InfantryClass::Debug_Dump(MonoClass * mono) const
{
	mono->Set_Cursor(0, 0);

	mono->Set_Cursor(1, 11);mono->Printf("%3d", Doing);
	mono->Set_Cursor(8, 11);mono->Printf("%3d", Fear);

	mono->Fill_Attrib(66, 13, 12, 1, IsTechnician ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(66, 14, 12, 1, IsStoked ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(66, 15, 12, 1, IsProne ? MonoClass::INVERSE : MonoClass::NORMAL);

	BASECLASS::Debug_Dump(mono);
}
#endif


/***********************************************************************************************
 * InfantryClass::InfantryClass -- The constructor for infantry objects.                       *
 *                                                                                             *
 *    This is the constructor used when creating an infantry unit. All values are required     *
 *    except for facing and position. If these are absent, then the infantry is created in     *
 *    a state of limbo -- not placed upon the map.                                             *
 *                                                                                             *
 * INPUT:   see below...                                                                       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/01/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
InfantryClass::InfantryClass(InfantryTypeClass const * type, HouseClass * house) :
	BASECLASS(house),
	Class((InfantryTypeClass *)type),
	Doing(DO_NOTHING),
	Comment(0),
	ProneStruggleTimer(0),
	LookTimer(0),
	IsTechnician(false),
	IsStoked(false),
	IsProne(false),
	IsZoneCheat(false),
	WasSelected(false),
	ShouldDeploy(false),
	IsDugInSafe(false),
	LandState(2),
	Fear(FEAR_NONE)
{
	Create_ID();
	Infantry.Add(this);

	Init();

	if (Class != NULL) {
		Locomotion = Create_Locomotor(Class->Locomotor);
		Locomotion->Link_To_Object(this);
	}

	PrimaryFacing.Set_ROT(127);
	TargetTracker.Add_Index(Fetch_ID(), this);

	// A country that lists this type in VeteranInfantry= makes its new infantry veterans.
	if (House != NULL && House->Class != NULL && Class != NULL && House->Class->VeteranInfantry.Is_In_List(Class)) {
		Veterancy.Set_Veteran(true);
	}

	// A house that has spied on a barracks gets its trainable infantry as veterans.
	if (House != NULL && House->IsBarracksInfiltrated && Class != NULL && Class->IsTrainable) {
		Veterancy.Set_Veteran(true);
	}

	// An Academy structure of the house raises the veterancy of its new trainable objects (Ares).
	if (House != NULL) {
		House->Apply_Academy(this);
	}
}


/***********************************************************************************************
 * InfantryClass::Init -- Initialize the infantry object system.                               *
 *                                                                                             *
 *    This routine will force the infantry object system into its empty initial state. It      *
 *    is called when the scenario needs to be cleared in preparation for a scenario load.      *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/08/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void InfantryClass::Init(void)
{
	BASECLASS::Init();

	if (House != NULL) {
		House->Tracking_Add(this);
	}

	if (Class != NULL) {

		Strength = Class->MaxStrength;
		EstimatedHealth = Strength;
		Shield.Init(Class);

		/*
		**	Civilians carry much less ammo than soldiers do.
		*/
		Ammo = Class->Initial_Ammo();

		IsCloakable = Class->IsCloakable;
	}
}


/***********************************************************************************************
 * InfantryClass::~InfantryClass -- Default destructor for infantry units.                     *
 *                                                                                             *
 *    This is the default destructor for infantry type units. It will put the infantry into    *
 *    a limbo state if it isn't already in that state and the game is still active.            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/10/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
InfantryClass::~InfantryClass(void)
{
	if (GameActive && Class != NULL) {

		if (House->Can_Build(Class, false, false) == -1) {
			House->IsRecalcNeeded = true;
		}

		/*
		**	Remove this member from any team it may be associated with. This must occur at the
		**	top most level of the inheritance hierarchy because it may call virtual functions.
		*/
		if (Team != NULL) {
			Team->Remove(this);
			Team = NULL;
		}

		House->Tracking_Remove(this);
		Limbo();
	}
	Detach_This_From_All(this);
	Infantry.Delete(this);
	TargetTracker.Remove_Index(Fetch_ID());
	IsActive = false;
}


// The picture of the pod an infantryman of the type falls in: DropPod.AirImage (Phobos), or POD.SHP without it and where that file is missing.
static ShapeSet const * Pod_Shape(InfantryTypeClass const * type)
{
	std::string const & own = type->Unit.Pod.AirImage.File;
	ShapeSet const * const shape = own.empty() ? NULL : (ShapeSet const *)MFCD::Retrieve(own.c_str());
	return(shape != NULL ? shape : (ShapeSet const *)MFCD::Retrieve("POD.SHP"));
}


// A virus death of a NotHuman soldier or a paradropper leaves no animation. gamemd builds the InfantryVirus animation, spawns one more
// particle of its particle type at the soldier and destroys the animation (InfantryClass::Destroy, 0x517FA0).
static void Spawn_Virus_Cloud(Coord const & coord)
{
	if (Rule->InfantryVirus == NULL) {
		return;
	}
	AnimClass * anim = new AnimClass(Rule->InfantryVirus, coord);
	if (anim != NULL) {
		if (anim->Class->SpawnsParticle != PARTICLE_NONE && GasSystem != NULL) {
			GasSystem->Spawn_Particle(ParticleTypes[anim->Class->SpawnsParticle], coord);
		}
		delete anim;
	}
}


/***********************************************************************************************
 * InfantryClass::Take_Damage -- Applies damage to the infantry unit.                          *
 *                                                                                             *
 *    This routine applies the damage specified to the infantry object. It is possible that    *
 *    this routine will DESTROY the infantry unit in the process.                              *
 *                                                                                             *
 * INPUT:   damage   -- The damage points to inflict.                                          *
 *                                                                                             *
 *          distance -- The distance from the damage center point to the object's center point.*
 *                                                                                             *
 *          warhead  -- The warhead type that is inflicting the damage.                        *
 *                                                                                             *
 *          source   -- Who is responsible for inflicting the damage.                          *
 *                                                                                             *
 * OUTPUT:  bool; Was the infantry unit destroyed by this damage?                              *
 *                                                                                             *
 * WARNINGS:   Since the infantry unit could be destroyed by this routine, be sure to check    *
 *             for this in the code that follows the call to Take_Damage().                    *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/08/1994 JLB : Created.                                                                 *
 *   11/22/1994 JLB : Shares base damage handler for techno objects.                           *
 *   03/31/1995 JLB : Revenge factor.                                                          *
 *=============================================================================================*/
ResultType InfantryClass::Take_Damage(int & damage, int distance, WarheadTypeClass const * warhead, TechnoClass * source, bool forced, bool no_crew, HouseClass * sourcehouse)
{
	ResultType res = RESULT_NONE;

	/*
	**	A prone soldier takes the warhead's ProneDamage share of the damage, truncated to whole
	**	points as gamemd's float-to-int helper does (_ftol, 0x007C5F00), but never less than one point.
	*/
	if (warhead != NULL && IsProne && damage > 0 && !forced) {
		damage = DamageRules::Prone_Damage(damage, warhead->ProneDamage);
	} else if (warhead != NULL && warhead->DeployedDamage != 1.0 && damage > 0 && !forced && Is_Deployed()) {
		// A deployed soldier takes the warhead's Damage.Deployed share instead, cut the same way (Ares).
		damage = DamageRules::Prone_Damage(damage, warhead->DeployedDamage);
	}

	/*
	**	A mutation warhead (InfantryDeath=9) does no damage to a soldier in the air, as gamemd's
	**	InfantryClass::Destroy (0x517FA0) does before it applies the damage.
	*/
	if (warhead != NULL && warhead->InfantryDeath == 9 && HeightAGL > 0) {
		damage = 0;
	}

	/*
	 * If the warhead is webby and we're not web immune, paralyze us.
	 */
	if (warhead != NULL && warhead->IsWebby && !Class->IsWebImmune) {
		damage = 0;
		int variation = Random_Pick(-warhead->WebDurationVariation, warhead->WebDurationVariation);
		int duration = warhead->WebDuration + variation;
		ProneStruggleTimer = std::max((int)ProneStruggleTimer, duration);

		Do_Action(DO_STRUGGLE, true, true);

		if (Tag != NULL) {
			Tag->Spring(TEVENT_PARALYZED, this, CELL_NONE, false, source);
		}
	}

	res = BASECLASS::Take_Damage(damage, distance, warhead, source, forced, no_crew, sourcehouse);

	if (res == RESULT_ALREADY_DESTROYED) return(res);

	/*
	** hack for dog: if you're hit by a dog, and you're the target, your
	** damage gets upped to max.
	*/

	if (res == RESULT_NONE) return(res);

	if (res == RESULT_DESTROYED) {
		Death_Announcement(source);
		Stop_Driver();
		Stun();
		Mission = MISSION_NONE;
		Assign_Mission(MISSION_GUARD);
		Commence();
		Kill_Cargo(source);

		bool delthis = false;
		if (forced && Class->IsCyborg) {
			delthis = true;
			if (IsToExplode) {
				new AnimClass(Rule->InfantryExplode, PositionCoord);
			}
		}

		// A soldier killed inside a transport shows nothing (Phobos).
		if (IsInLimbo && Transporter != NULL) {
			delthis = true;
		} else if (HeightAGL <= 10 && Map[(Coord const &)PositionCoord].Land_Type() == LAND_WATER && IsToExplode) {
			Spawn_Wake(PositionCoord);
			new AnimClass(Rule->SplashList[0], PositionCoord + Coord(0,0,3));
			delthis = true;
		} else if (Class->IsCyborg && IsProne) {
			new AnimClass(Rule->InfantryExplode, PositionCoord);
			delthis = true;
		} else if (Class->IsJumpJet) {
			new AnimClass(Rule->InfantryExplode, PositionCoord);
			delthis = true;
		} else {

			/*
			**	The type of warhead determines the animation the infantry
			**	will perform when killed.
			*/
			int infdeath = warhead != NULL ? warhead->InfantryDeath : 0;

			// A soldier killed while parachuting always bursts apart, whatever the warhead.
			if (Doing == DO_PARADROP) {
				if (infdeath == 8) {
					Spawn_Virus_Cloud(PositionCoord);
				}
				infdeath = 3;
			}

			// A laser fence kill electrocutes even a parachuting soldier.
			if (source != NULL && source->RTTI == RTTI_BUILDING && reinterpret_cast<BuildingClass*>(source)->Class->IsLaserFence) {
				infdeath = 5;
			}

			/*
			**	A mutation turns the soldier into the infantryman of the animation's MakeInfantry for the
			**	killer's house. It needs ground the soldier can walk on (or a bridge), a free spot in the
			**	cell and no building there. The animation takes the attacker's palette and house.
			*/
			auto const mutate = [&](AnimTypeClass const * mutate_type) -> bool {
				Clear_Occupy_Bit(PositionCoord);
				CellClass & mutate_cell = Map[(Coord const &)PositionCoord];
				bool const building_here = mutate_cell.Cell_Building() != NULL;
				bool mutated = false;
				if (Ground[mutate_cell.Land_Type()].Cost[SPEED_FOOT] != 0 || IsOnBridge) {
					mutated = mutate_cell.Closest_Free_Spot(PositionCoord) != COORD_NONE && !building_here;
				}
				if (mutated) {
					Set_Occupy_Bit(PositionCoord);
					if (mutate_type != NULL) {
						AnimClass * mutate_anim = new AnimClass(mutate_type, PositionCoord);
						HouseClass const * owner = source != NULL ? source->House : sourcehouse;
						if (mutate_anim != NULL) {
							// MakeInfantryOwner can give the soldier to another house than the killer's (Ares).
							HousesType const chosen = AnimClass::Make_Infantry_Owner(mutate_type, owner, owner, House);
							if (chosen != HOUSE_NONE && chosen < Houses.Count()) {
								owner = Houses[chosen];
							}
							if (owner != NULL) {
								mutate_anim->AlternativeDrawer = ColorSchemes[House_Display_Scheme(owner)]->Converter;
								mutate_anim->OwnerHouse = (HousesType)owner->HeapID;
							}
							mutate_anim->Mark_Infantry_Spot(true);
						}
					}
				}
				return(mutated);
			};

			// A warhead's InfDeathAnim has a soldier that is not NotHuman=yes die with that animation, in place of InfDeath (Ares).
			if (warhead != NULL && warhead->InfDeathAnim != NULL && !Class->IsNotHuman) {
				if (warhead->InfDeathAnim->MakeInfantry != -1) {
					if (mutate(warhead->InfDeathAnim)) {
						delthis = true;
					} else {
						Do_Action(DO_EXPLOSION_DEATH, true);
					}
				} else {
					new AnimClass(warhead->InfDeathAnim, PositionCoord);
					delthis = true;
				}
			} else if (Class->DeathAnims.Count() > 0) {
				int const index = (infdeath >= 0 && infdeath < Class->DeathAnims.Count()) ? infdeath : 0;
				if (Class->DeathAnims[index] != NULL) {
					AnimClass * death = new AnimClass(Class->DeathAnims[index], PositionCoord);
					// gamemd starts a DeathAnims animation with no owner, so its soldier goes to the civilian house unless MakeInfantryOwner names another (Ares).
					if (death != NULL && Class->DeathAnims[index]->MakeInfantry != -1 && Class->DeathAnims[index]->MakeInfantryOwner != AnimTypeClass::MAKE_OWNER_INVOKER) {
						HouseClass const * killer_house = source != NULL ? source->House : sourcehouse;
						death->OwnerHouse = AnimClass::Make_Infantry_Owner(Class->DeathAnims[index], House, killer_house, House);
					}
				}
				delthis = true;
			} else {
				/*
				**	Yuri's Revenge's death types (InfantryClass::Destroy, 0x517FA0 in gamemd). The
				**	animation types come from the rules, and a death whose animation is not set
				**	removes the infantryman without one.
				*/
				AnimTypeClass const * deathanim = NULL;

				// A NotHuman= type dies with its own first death sequence from every warhead, and plays
				// the virus animation beside it when the warhead is a virus.
				bool const own_death = Class->IsNotHuman && Doing != DO_PARADROP;
				if (own_death) {
					int const sequence = warhead != NULL ? warhead->Kills.NotHumanSequence : -1;
					DoType const death = (DoType)(DO_GUN_DEATH + Not_Human_Death(*Class, sequence) - 1);
					if (sequence > 0 || death != DO_GUN_DEATH) {
						AUTOTEST_LOG("death of %s with sequence %d\n", Class->Name(), death - DO_GUN_DEATH + 1);
					}
					Do_Action(death, true);
					if (infdeath == 8) {
						Spawn_Virus_Cloud(PositionCoord);
					}
					infdeath = 1;
				}

				switch (infdeath) {
					default:
					case 0:
						break;

					case 1:
						Do_Action(DO_GUN_DEATH, true);
						break;

					case 2:
						Do_Action(DO_EXPLOSION_DEATH, true);
						break;

					case 9:
						// Otherwise he dies with the Die2 sequence. The InfantryMutate animation's MakeInfantry
						// entry turns into a new infantryman for the killer's house.
						if (!mutate(Rule->InfantryMutate)) {
							Do_Action(DO_EXPLOSION_DEATH, true);
							infdeath = 2;
						}
						break;

					case 3:
						deathanim = Rule->InfantryExplode;
						break;

					case 4:
						deathanim = Rule->FlamingInfantry;
						break;

					case 5:
						// InfantryElectrocuted names the animation; Ares rules then look for ELECTRO, and Yuri's Revenge
						// takes the second entry of [Animations].
						deathanim = Rule->InfantryElectrocuted;
						if (deathanim == NULL && Are_Ares_Rules()) {
							AnimType const named = AnimTypeClass::From_Name("ELECTRO");
							deathanim = named != ANIM_NONE ? AnimTypes[named] : NULL;
						}
						if (deathanim == NULL) {
							deathanim = AnimTypes.Count() > ANIM_ELECT_DIE ? AnimTypes[ANIM_ELECT_DIE] : NULL;
						}
						break;

					case 6:
						deathanim = Rule->InfantryHeadPop;
						break;

					case 7:
						deathanim = Rule->InfantryNuked;
						break;

					case 8:
						deathanim = Rule->InfantryVirus;
						break;

					case 10:
						deathanim = Rule->InfantryBrute;
						break;
				}

				if (infdeath != 1 && infdeath != 2) {
					if (deathanim != NULL) {
						new AnimClass(deathanim, PositionCoord);
					}
					delthis = true;
				}
			}
		}

		if (delthis) {
			// A Crashable soldier killed in the air falls instead of vanishing. Any other, or one that cannot
			// fall, is deleted (InfantryClass::Destroy, 0x517FA0).
			if (!Class->IsCrashable || !Crash(NULL)) {
				Delete_Me();
			}
		}
		return(res);
	}

	/*
	**	When infantry gets hit, it gets scared.
	*/
	if (res != RESULT_DESTROYED) {
		Coord source_coord = (source) ? source->PositionCoord : COORD_NONE;

		/*
		**	If an engineer is damaged and it is just sitting there, then tell it
		**	to go do something since it will definitely die if it doesn't.
		*/
		if (!House->Is_Human_Player() && Class->IsEngineer && (Mission == MISSION_GUARD || Mission == MISSION_GUARD_AREA)) {
			Assign_Mission(MISSION_HUNT);
		}

		if (source != NULL && !(warhead != NULL && warhead->Is_Scatter_Prevented())) {
			Scatter(source_coord);
		}

		if (Rule->IsBerzerkAllowed && Class->IsCyborg && !IsBerzerk && res == RESULT_HALF) {
			IsBerzerk = true;
			Assign_Mission(MISSION_GUARD_AREA);
		}

		if (source != NULL && Fear < FEAR_SCARED) {
			if (Class->IsFraidyCat) {
				Fear = FEAR_MAXIMUM;
			} else if (!Class->IsFearless && !Has_Ability(ABILITY_FEARLESS)) {
				Fear = FEAR_SCARED;
			}
		} else {

			if (!Class->IsFearless && !Has_Ability(ABILITY_FEARLESS)) {
				/*
				**	Increase the fear of the infantry by a bit. The fear increases more
				**	quickly if the infantry is damaged.
				*/
				int morefear = 50;
				if (HealthRatio > Rule->ConditionRed) morefear /= 2;
				if (HealthRatio > Rule->ConditionYellow) morefear /= 2;
				Fear = FearType(std::min<int>((int)Fear + morefear, FEAR_MAXIMUM));
			}
		}
	}

	return(res);
}


/***********************************************************************************************
 * InfantryClass::Shape_Number -- Fetch the shape number for this infantry.                    *
 *                                                                                             *
 *    This will determine the shape number to use for this infantry soldier. The shape number  *
 *    is relative to the shape file associated with this infantry unit.                        *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the shape number for this infantry object to be used when drawing.    *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
int InfantryClass::Shape_Number(void) const
{
	InfantryRenderItem item;
	Fill_Shape(item);
	return(Shape_Number_Of(item));
}


/// <summary>
/// Fills the values the shape number is worked out from. This is controlled by what choreograph
/// sequence the infantry is performing, it's facing, and whether it is prone.
/// </summary>
void InfantryClass::Fill_Shape(InfantryRenderItem & item) const
{
	item.Class = Class;
	DoType doit = Doing;
	// With no sequence the soldier stands ready, or treads water over a water cell that is not under a bridge (InfantryClass::DrawShape, 0x518D80).
	if (doit == DO_NOTHING) {
		doit = (Map[Get_Cell()].Land_Type() == LAND_WATER && !IsOnBridge) ? DO_TREAD : DO_STAND_READY;
	}
	item.Doing = doit;
	item.Stage = Fetch_Stage();
	item.Facing = PrimaryFacing;
	item.IsFacingTarget = Is_JumpJet() && TarCom != NULL && !Class->IsJumpJetTurn;
	item.TargetFacing = item.IsFacingTarget ? Direction(TarCom).As_Dir32() : 0;
}


/// <summary>
/// Works out the shape number from what Fill_Shape gathered. A facing turning at the moment reads part way between
/// two game frames, so this is worked out at each draw.
/// </summary>
int InfantryClass::Shape_Number_Of(InfantryRenderItem const & item)
{
	DoInfoStruct const & control = item.Class->DoControls[item.Doing];

	/*
	**	The infantry shape is always modulo the number of animation frames
	**	of the action stage that the infantry is doing.
	*/
	int shapenum = item.Stage % std::max(control.Count, 1);

	/*
	**	If facing makes a difference, then the shape number will be incremented
	**	by the facing accordingly.
	*/
	if (control.Jump > 0) {
		int const facing = item.IsFacingTarget ? item.TargetFacing : DirType(item.Facing.Current()).As_Dir32();
		shapenum += HumanShape[facing] * control.Jump;
	}

	/*
	**	Finally, the shape number is biased according to the starting frame number for
	**	that action in the infantry shape file.
	*/
	return(shapenum + control.Frame);
}


/***********************************************************************************************
 * InfantryClass::Draw_It -- Draws a unit object.                                              *
 *                                                                                             *
 *    This routine is the one that actually draws a unit object. It displays the unit          *
 *    according to its current state flags and centered at the location specified.             *
 *                                                                                             *
 * INPUT:   x,y   -- The X and Y coordinate of where to draw the unit.                         *
 *                                                                                             *
 *          window   -- The clipping window to use.                                            *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/20/1994 JLB : Created.                                                                 *
 *   06/27/1994 JLB : Takes a window parameter.                                                *
 *   08/15/1994 JLB : Converted to infantry support.                                           *
 *   08/14/1996 JLB : Simplified.                                                              *
 *=============================================================================================*/
void InfantryClass::Draw_It(Point2D const & xpoint, Rect const & cliprect) const
{
	static int _zadj = -10;

	Point2D point = xpoint;
	Cell cell = Get_Target_Cell();

	if (CurrentTube == -1) {
		ClassID const clsid = Locomotion_Class_ID(Locomotion.get());

		if (HeightAGL > 0 && clsid == ClassID_BallisticLocomotion) {
			ShapeSet const * shapefile = Pod_Shape(Class);
			Point2D spoint = xpoint + Point2D(Locomotion->Shadow_Point());
			Draw_Shape(
				*LogicalSurface,
				*NormalDrawer,
				shapefile,
				Locomotion->Drawing_Code(),
				spoint,
				cliprect,
				ShapeFlags_Type(SHAPE_ZGRAD|SHAPE_ALPHA|SHAPE_WIN_REL|SHAPE_CENTER|SHAPE_DARKEN),
				NULL,
				Get_Z_Adjust() - 2
			);

			Map[cell];
			Map[cell];

			Draw_Object(shapefile, Locomotion->Drawing_Code(), xpoint, cliprect, DIR_N, 256, 0, ZGRAD_90DEG, false, NORMAL_LIGHT);
		} else {

			/*
			**	Verify the legality of the unit class by seeing if there is shape imagery for it. If
			**	there is no shape image, then it certainly can't be drawn -- bail.
			*/
			ShapeSet const * shapefile = (ShapeSet const *)Get_Image_Data();

			if (shapefile == NULL) return;

			TacticalMap->Add_To_Selectables((ObjectClass *)this, point);

			int const brightness = Draw_Brightness();
			int const height = Draw_Shadow_Height();

			// The shadow is frame 1 of INFSHDW.SHP on the ground, not a copy of the body (gamemd InfantryClass::DrawIt 0x519552).
			if (height > 0) {
				ShapeSet const * blob = (ShapeSet const *)MFCD::Retrieve("INFSHDW.SHP");
				if (blob != NULL) {
					Draw_Shape(
						*LogicalSurface,
						*NormalDrawer,
						blob,
						1,
						point + Point2D(0, -IonBlastYDrawOffset) + Point2D(0, TacticalMap->Z_Lepton_To_Pixel(height)),
						cliprect,
						ShapeFlags_Type(SHAPE_ZGRAD|SHAPE_WIN_REL|SHAPE_CENTER|SHAPE_DARKEN),
						NULL,
						-5 - TacticalMap->Z_Lepton_To_Pixel(PositionCoord.Z - height)
					);
				}
			}

			Draw_Object(shapefile, Shape_Number(), point + Point2D(0, -IonBlastYDrawOffset), cliprect, DIR_N, 256, _zadj, ZGRAD_90DEG, false, brightness);
		}
	} else {
		TacticalMap->Add_To_Selectables((ObjectClass *)this, point);
	}

	BASECLASS::Draw_It(point, cliprect);
}


/// <summary>
/// Fetches the brightness this soldier's cell gives it, which a bridge over or under it changes, before a flash,
/// the Iron Curtain or a tint.
/// </summary>
int InfantryClass::Draw_Brightness(void) const
{
	Cell const tcell = Get_Target_Cell();
	int brightness;
	if (Jumpjet_Brightness(brightness)) {
		return(brightness + Rule->ExtraInfantryLight);
	}
	if (IsOnBridge || (Map[(Coord const &)PositionCoord].IsOvershadowed && PositionCoord.Z > Map.Get_Height_GL(PositionCoord) + (BRIDGE_LEPTON_HEIGHT / 2))) {
		int light = IonStormClass::Level_Light() * (HeightAGL / (2 * LEVEL_LEPTON_H));
		brightness = Map[tcell].Brightness + light;
	} else {
		brightness = Map[tcell].Brightness + (Map[(Coord const &)PositionCoord].IsOvershadowed ? -500 : 0);
	}
	return(brightness + Rule->ExtraInfantryLight);
}


/// <summary>
/// Fetches how high above the ground the soldier's blob shadow is drawn: the height above the ground, less a bridge's
/// deck when the soldier is over a cell the bridge passes over.
/// </summary>
int InfantryClass::Draw_Shadow_Height(void) const
{
	int height = HeightAGL;
	CellClass * cellptr = &Map[(Coord const &)PositionCoord];

	if (cellptr->IsUnderBridge && height >= BRIDGE_LEPTON_HEIGHT) {
		if ((cellptr->IsBridgeEastWest && cellptr->Adjacent_Cell(FACING_N).IsUnderBridge) ||
			(!cellptr->IsBridgeEastWest && cellptr->Adjacent_Cell(FACING_W).IsUnderBridge)) {
			height -= BRIDGE_LEPTON_HEIGHT;
		}
	}
	return(height);
}


/// <summary>
/// Gives the depth adjustment of the soldier, which reads the cells around it, from the item when none of what it
/// depends on has changed: the soldier's cell and facing, and the terrain (RenderScene_Terrain_Changed). A soldier
/// on a ramp is always worked out again, as the overlays beside the ramp can change it.
/// </summary>
int InfantryClass::Cached_Z_Adjust(InfantryRenderItem & item) const
{
	// What the height and the locomotion add is worked out each time; the rest is the cells' part.
	int const added = (Locomotion ? Locomotion->Z_Adjust() : 0) - TacticalMap->Z_Lepton_To_Pixel(Get_Height());
	InfantryRenderItem::ZAdjustKey key;
	key.Position = PositionCell;
	key.Placed = Get_Cell();
	key.Facing = (int)PrimaryFacing.Current().As_Dir8();
	key.IsOnBridge = IsOnBridge;
	key.Stamp = RenderScene_Terrain_Stamp();

	if (item.IsZAdjustKnown && key.Position == item.ZAdjustFrom.Position && key.Placed == item.ZAdjustFrom.Placed
		&& key.Facing == item.ZAdjustFrom.Facing && key.IsOnBridge == item.ZAdjustFrom.IsOnBridge
		&& key.Stamp == item.ZAdjustFrom.Stamp) {
		RenderScene_Count_Z_Adjust(true);
		return(item.ZAdjustRest + added);
	}
	RenderScene_Count_Z_Adjust(false);
	int const adjust = Get_Z_Adjust();
	item.ZAdjustFrom = key;
	item.ZAdjustRest = adjust - added;
	item.IsZAdjustKnown = Map[PositionCell].Ramp == 0;
	return(adjust);
}


/// <summary>
/// Fills the render item with what the draws of this soldier read. A soldier in limbo is not drawn, so only the
/// values that say so are filled.
/// </summary>
void InfantryClass::Fill_Render(InfantryRenderItem & item) const
{
	item.IsInLimbo = IsInLimbo;
	if (IsInLimbo) {
		return;
	}

	item.Place = Render_Coord();
	item.PreviousPlace = RenderPrevCoord;
	item.IsFogged = Scen->Special.IsFogOfWar && Map.Is_Fogged(PositionCoord);
	item.IsInTube = CurrentTube != -1;
	item.IsInTransport = IsInTransport;
	item.Height = Height;
	item.HeightAGL = HeightAGL;
	item.IonBlastOffset = IonBlastYDrawOffset;
	item.Image = (ShapeSet const *)Get_Image_Data();
	item.ZAdjust = Cached_Z_Adjust(item);
	item.Brightness = Drawn_Brightness(Draw_Brightness());
	item.ShadowHeight = Draw_Shadow_Height();
	item.PlaceZ = PositionCoord.Z;

	item.Visual = Visual_Character();
	item.IsCloakStaged = CloakingDevice.Fetch_Stage() != 0;
	item.IsWarpFading = Is_Warp_Fading();
	item.Drawer = Shape_Drawer();
	item.DisguiseShimmer = Disguise_Shimmer_Flags();
	// A spy of another house looks like a soldier of the viewer's house.
	if (!IsOwnedByPlayer && Class->IsDisguised) {
		item.Drawer = ColorSchemes[House_Display_Scheme(PlayerPtr)]->Converter;
	}

	item.IsParachuting = HeightAGL > 0 && Locomotion_Class_ID(Locomotion.get()) == ClassID_BallisticLocomotion;
	if (item.IsParachuting) {
		item.ChuteShadowOffset = Point2D(Locomotion->Shadow_Point());
		item.ChuteFrame = Locomotion->Drawing_Code();
		item.ChuteBrightness = Drawn_Brightness(NORMAL_LIGHT);
	}
	Fill_Shape(item);
}


/// <summary>
/// Renders a soldier from its render item, as Render does from the soldier.
/// </summary>
/// <param name="cliprect">The clipping rectangle to draw within. It is narrowed to the
/// tactical map before use.</param>
/// <param name="forced">Should the soldier be drawn even if it did not ask for a
/// redraw?</param>
/// <returns>bool; Was the soldier drawn?</returns>
bool InfantryClass::Render_Item(InfantryRenderItem const & item, Rect & cliprect, bool forced)
{
	if (MainWindow && !((forced || item.IsToDisplay) && !item.IsInLimbo)) {
		return(false);
	}
	Point2D point;
	if (!TacticalMap->Coord_To_Pixel(item.Place, point)) {
		return(false);
	}
	point += ObjectClass::Render_Blend_Offset_Between(item.Place, item.PreviousPlace);

	cliprect = Intersect(cliprect, TacticalRect);
	if (cliprect.X > TacticalRect.X) {
		point.X += TacticalRect.X - cliprect.X;
	}
	if (cliprect.Y > TacticalRect.Y) {
		point.Y += TacticalRect.Y - cliprect.Y;
	}

	bool const shifted = Options.GpuVoxelSubpixel;
	if (shifted) {
		float x = 0.0f;
		float y = 0.0f;
		ObjectClass::Render_Sub_Offset_Between(item.Place, item.PreviousPlace, x, y);
		GpuDraw_Set_Voxel_Shift(x, y);
	}
	Draw_Item(item, point, cliprect);
	if (shifted) {
		GpuDraw_Set_Voxel_Shift(0.0f, 0.0f);
	}
	return(true);
}


/// <summary>
/// Draws a soldier from its render item, as Draw_It does from the soldier.
/// </summary>
/// <param name="point">The screen location to draw the soldier at (centered).</param>
/// <param name="cliprect">The clipping rectangle to draw within.</param>
void InfantryClass::Draw_Item(InfantryRenderItem const & item, Point2D const & point, Rect const & cliprect)
{
	static int const body_depth = -10;
	// The click list names the soldier and never follows the pointer.
	ObjectClass * const object = const_cast<ObjectClass *>(item.Owner);

	if (item.IsInTube) {
		TacticalMap->Add_To_Selectables(object, point);
		return;
	}

	if (item.IsParachuting) {
		ShapeSet const * shapefile = Pod_Shape(static_cast<InfantryClass const *>(object)->Class);
		Draw_Shape(*LogicalSurface, *NormalDrawer, shapefile, item.ChuteFrame, point + item.ChuteShadowOffset, cliprect, ShapeFlags_Type(SHAPE_ZGRAD|SHAPE_ALPHA|SHAPE_WIN_REL|SHAPE_CENTER|SHAPE_DARKEN), NULL, item.ZAdjust - 2);
		Draw_Item_Body(item, shapefile, item.ChuteFrame, point, cliprect, 0, item.ChuteBrightness);
		return;
	}

	if (item.Image == NULL) {
		return;
	}
	TacticalMap->Add_To_Selectables(object, point);

	// The shadow is frame 1 of INFSHDW.SHP on the ground, not a copy of the body (gamemd InfantryClass::DrawIt 0x519552).
	if (item.ShadowHeight > 0) {
		ShapeSet const * blob = (ShapeSet const *)MFCD::Retrieve("INFSHDW.SHP");
		if (blob != NULL) {
			Draw_Shape(*LogicalSurface, *NormalDrawer, blob, 1, point + Point2D(0, -item.IonBlastOffset) + Point2D(0, TacticalMap->Z_Lepton_To_Pixel(item.ShadowHeight)), cliprect, ShapeFlags_Type(SHAPE_ZGRAD|SHAPE_WIN_REL|SHAPE_CENTER|SHAPE_DARKEN), NULL, -5 - TacticalMap->Z_Lepton_To_Pixel(item.PlaceZ - item.ShadowHeight));
		}
	}

	Draw_Item_Body(item, item.Image, Shape_Number_Of(item), point + Point2D(0, -item.IonBlastOffset), cliprect, body_depth, item.Brightness);
}


/// <summary>
/// Draws a shape of a soldier and its shadow as Techno_Draw_Object does for a soldier, from the render item.
/// </summary>
/// <param name="zadjust">The depth adjustment before the soldier's own.</param>
/// <param name="brightness">The brightness after a flash, the Iron Curtain and a tint.</param>
void InfantryClass::Draw_Item_Body(InfantryRenderItem const & item, ShapeSet const * shapefile, int shapenum, Point2D const & point, Rect const & cliprect, int zadjust, int brightness)
{
	ShapeFlags_Type flags = SHAPE_NORMAL;
	if (!Visual_Shape_Flags(item.Visual, item.IsCloakStaged, flags)) {
		return;
	}
	// Warping out or in draws the soldier half see-through.
	if (item.IsWarpFading) {
		flags = ShapeFlags_Type(flags|SHAPE_TRANSLUCENT50);
	}
	flags = ShapeFlags_Type(flags|item.DisguiseShimmer);

	// A soldier in the air has no shadow of its own and is sorted by its height.
	bool shadow = DrawShapeShadows;
	if (item.HeightAGL == 0) {
		zadjust += item.ZAdjust;
	} else {
		zadjust -= TacticalMap->Z_Lepton_To_Pixel(item.Height);
		shadow = false;
	}

	flags = ShapeFlags_Type(flags|SHAPE_ZGRAD|SHAPE_ALPHA);
	Draw_Shape_And_Shadow(item.Visual, *item.Drawer, shapefile, shapenum, point, cliprect, flags, zadjust, ZGRAD_90DEG, brightness, NULL, 0, Point2D(0, 0), shadow, item.Height, item.IsInTransport);
}


// gamemd repairs an occupiable building of a multiplayer-passive house as it would an ally's (0x51E3B0, 0x519630).
static bool Is_Passive_Occupiable_Building(BuildingClass const * building)
{
	return(building->House->Class->IsMultiplayPassive && building->Class->IsCanBeOccupied);
}


/***********************************************************************************************
 * InfantryClass::Per_Cell_Process -- Handles special operations that occur once per cell.     *
 *                                                                                             *
 *    This routine will handle any special operations that need to be performed once each      *
 *    cell travelled. This includes radioing a transport that it is now clear and the          *
 *    transport is free to leave.                                                              *
 *                                                                                             *
 * INPUT:   why   -- Specifies the circumstances under which this routine was called.          *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/08/1994 JLB : Created.                                                                 *
 *   03/01/1995 JLB : Capture building options.                                                *
 *   05/31/1995 JLB : Capture is always successful now.                                        *
 *=============================================================================================*/
void InfantryClass::Per_Cell_Process(PCPType why)
{
	BENCH_SCOPE(BENCH_PCP);
	CellClass * cellptr = &Map[Get_Coord()];

	if (why == PCP_END) {
		if (Garrison_Arrival(cellptr)) {
			return;
		}

		if (Capture_Arrival(cellptr)) {
			return;
		}

		if (Transport_Arrival()) {
			return;
		}

		if (Sabotage_Arrival(cellptr)) {
			return;
		}

		Release_Tether(cellptr);

		Settle_Into_Cell();

		if (Take_Cell_Hazard_Damage()) {
			return;
		}
	}

	if (IsActive) {
		BASECLASS::Per_Cell_Process(why);
	}
}


bool InfantryClass::Garrison_Arrival(CellClass * cellptr)
{
	// A soldier that reaches the structure it was sent to garrison on the Capture mission goes inside, as gamemd's
	// InfantryClass cell arrival (0x519630, the branch at 0x51967F) does; one that may no longer enter is turned away.
	// An Assaulter that is not an Occupier kills the occupants instead of joining them. Either way a soldier that stays out steps
	// away from the structure's centre, as gamemd's 0x5196D1 and 0x522910 do.
	if (Mission == MISSION_CAPTURE && (Class->IsOccupier || Class->IsAssaulter) && NavCom != NULL && NavCom->RTTI == RTTI_BUILDING) {
		BuildingClass * building = (BuildingClass *)NavCom;
		if (building == cellptr->Cell_Building()) {
			if (building->Can_Be_Occupied_By(this)) {
				if (building->Tag) {
					building->Tag->Spring(TEVENT_PLAYER_ENTERED, this);
				}
				Assign_Destination(NULL);
				ArchiveTarget = NULL;
				if (Class->IsOccupier) {
					building->Occupy(this);
				} else {
					building->Kill_Occupants(this);
					Scatter(building->Center_Coord(), true, true);
				}
			} else {
				Assign_Destination(NULL);
				Scatter(building->Center_Coord(), true, true);
			}
			return(true);
		}
	}
	return(false);
}


void InfantryClass::Repair_Bridge_Hut(TechnoClass * tech)
{
	if (House->Is_Player_Control() && Submit_Radar_Event(RADAREVENT_FACTORY_FOUND, Get_Coord().As_Cell())) {
		Speak(VOX_BRIDGE_REPAIRED);
	}
	Sound_Effect(Rule->RepairBridgeSound, tech->Center_Coord());

	bool train = false;
	bool wood = false;
	for (int y = -2; y < 3; y++) {
		for (int x = -2; x < 3; x++) {
			Cell cell = (Cell)Cell(PositionCell + Cell(x, y));
			IsometricTileType ittype = Map[cell].ITType;
			if (ittype >= IsometricTileTypeClass::TrainBridgeSet && ittype < IsometricTileTypeClass::TrainBridgeSet + TRAIN_BRIDGE_COUNT) {
				train = true;
			}
			if (Map[cell].Overlay >= OVERLAY_LOWBRIDGE_01 && Map[cell].Overlay <= OVERLAY_LOWBRIDGE_28) {
				wood = true;
			}
		}
	}

	// gamemd's engineer repair (InfantryClass.c) uses the wood walker when a wood piece is in the five-cell square, and
	// otherwise RepairConcreteBridgeAt (0x573540), which repairs a high bridge when no concrete piece is near.
	if (train) {
		Map.Repair_Train_Bridge(PositionCell);
	} else if (wood) {
		Map.Repair_Bridge(PositionCell);
	} else {
		Map.Repair_Concrete_Bridge(PositionCell);
	}
	for (int i = Infantry.Count() - 1; i >= 0; i--) {
		Infantry[i]->Detach(tech, false);
	}
	tech->Scatter_Incoming_Infantry();
}


bool InfantryClass::Engineer_Arrival(TechnoClass * tech)
{
	// are we trying to repair a bridge?
	if (tech->RTTI == RTTI_BUILDING && ((BuildingClass*)tech)->Class->IsBridgeRepairHut) {
		Repair_Bridge_Hut(tech);
	}

	/*
	**	An engineer will either mega-repair a friendly, allied or
	**	occupiable multiplayer-passive building or it will damage/capture
	**	an enemy building. Whether it damages or captures depends on how
	**	badly damaged the enemy building is.
	*/
	else if (House->Is_Ally(tech) || (tech->RTTI == RTTI_BUILDING && Is_Passive_Occupiable_Building((BuildingClass *)tech))) {
		// A whole building takes nothing, so the engineer lives and walks away (the engineer arrival in 0x519630).
		if (tech->Strength == tech->TClass->MaxStrength) {
			Assign_Destination(NULL);
			Scatter(tech->Center_Coord(), true, true);
			return(false);
		}
		if (tech->RTTI != RTTI_BUILDING || ((BuildingClass *)tech)->Class->IsEngineerRepairable || ((BuildingClass *)tech)->Class->IsMobileWar) {
			tech->Renovate(Class);
		}
	} else {
		bool iscapturable = false;
		if (tech->RTTI == RTTI_BUILDING) {
			iscapturable = ((BuildingClass *)tech)->Class->IsCaptureable;
		}

		if (tech->RTTI == RTTI_BUILDING && ((BuildingClass *)tech)->Engineer_Rule() != EngineerRules::RuleType::CAPTURE) {
			int damage = ((BuildingClass *)tech)->Engineer_Damage();
			if (damage > 0) {
				tech->Take_Damage(damage, 0, Rule->C4Warhead, this, true);
			}
			// The blast of a structure that EngineerDamage destroys may have killed the engineer.
			if (!IsActive) {
				return(false);
			}
		} else if (iscapturable) {
			// A building that is being sold or warped out cannot be taken, and the engineer lives.
			if (tech->Mission == MISSION_DECONSTRUCTION || tech->IsBeingWarpedOut) {
				Assign_Destination(NULL);
				Scatter(tech->Center_Coord(), true, true);
				return(false);
			}
			if (tech->Tag) {
				tech->Tag->Spring(TEVENT_PLAYER_ENTERED, this);
			}
			tech->House->IsThieved = true;
			if (Tag && Tag->Is_To_Inherit()) {
				tech->Attach_Tag(Tag);
			}
			tech->Captured(House);
			tech->EnteredByInfType = Class->HeapID;
			tech->Scatter_Incoming_Infantry();
		}
	}
	return(true);
}


void InfantryClass::Infiltrate_Building(TechnoClass * tech)
{
	if (tech->Tag) {
		tech->Tag->Spring(TEVENT_PLAYER_ENTERED, this);
	}

	if (Class->IsEngineer) {
		if (!Engineer_Arrival(tech)) {
			return;
		}
	} else if (!Class->IsAgent) {
		// A soldier that infiltrates but is neither engineer nor agent takes nothing and walks out (0x519630).
		Assign_Destination(NULL);
		Scatter(tech->Center_Coord(), true, true);
		return;
	} else {
		// The announcer file names the infiltration lines as the building gives up its secrets instead.
		if (House->Is_Player_Control() && !Is_Eva_Loaded()) Speak(VOX_BUILDING_INFILTRATED);
		((BuildingClass *)tech)->Spied_By(House);
	}
	if (Tag) {
		Tag->Spring(TEVENT_DESTROYED_ANY, this);
	}
	Delete_Me();
}


bool InfantryClass::Capture_Arrival(CellClass * cellptr)
{
	/*
	**	If the infantry unit is entering a cell that contains the building it is trying to
	**	capture, then capture it.
	*/
	if (Mission == MISSION_CAPTURE || Mission == MISSION_GUARD_AREA || Mission == MISSION_PATROL) {
		if (NavCom != NULL && NavCom->Is_Techno() && ((TechnoClass*)NavCom)->Considered_Vehicle()) {
			TechnoClass * tech = (TechnoClass *)NavCom;
			if (tech != NULL) {
				if (PositionCell == tech->PositionCell) {
					if (Is_Theft_Refused(tech)) {
						Assign_Destination(NULL);
						Enter_Idle_Mode();
						return(true);
					}
					Spring_Tag_If_Waiting(*tech, TEVENT_VEHICLE_TAKEN_BY_HOUSE, this);
					Spring_Tag_If_Waiting(*tech, TEVENT_VEHICLE_TAKEN, this);
					if (tech->Tag) {
						tech->Tag->Spring(TEVENT_PLAYER_ENTERED, this);
					}
					tech->Detach_All(false);
					if (Class->VehicleThiefEnterSound != VOC_NONE && Is_Vehicle_Captor(tech)) {
						Sound_Effect(Class->VehicleThiefEnterSound, tech->PositionCoord);
					}
					Break_Mind_Control_For_Theft(tech);
					tech->Captured(House);
					tech->IsDriverKilled = false;
					if (Class->IsVehicleThief) {
						tech->PilotsKilled = ObjectKeyRules::Pilots_Killed_After_Theft(tech->PilotsKilled, Class->VehicleThiefKillPilots);
					}
					if (!Class->IsVehicleThief || !Class->IsVehicleThiefOneTime) {
						tech->EnteredByInfType = Class->HeapID;
					}
					tech->Scatter_Incoming_Infantry();
					if (Tag && Tag->Is_To_Inherit()) {
						tech->Attach_Tag(Tag);
					}
					if (Tag) {
						Tag->Spring(TEVENT_DESTROYED_ANY, this);
					}
					Delete_Me();
					return(true);
				} else {
					Coord destination = Locomotion->Destination();
					if (destination == COORD_NONE || PositionCell == Cell(destination)) {
						Assign_Destination(NavCom);
						return(true);
					}
				}
			}
		}

		TechnoClass * tech = cellptr->Cell_Building();

		if (tech != NULL && (tech == NavCom || tech == TarCom)) {
			Infiltrate_Building(tech);
			return(true);
		} else {
			if (NavCom == NULL) {
				if (CurrentMission != MISSION_GUARD_AREA) {
					Enter_Idle_Mode();
				}
				if (Map[Get_Coord()].Cell_Building()) {
					Scatter(COORD_NONE, true);
				}
			}
		}
	}
	return(false);
}


bool InfantryClass::Transport_Arrival(void)
{
	/*
	**	Infantry entering a transport vehicle will break radio contact
	**	at attach itself to the transporter.
	*/
	TechnoClass * techno;
	if (Class->IsVehicleThief) {
		techno = Get_Cell_Ptr()->Cell_Unit(IsOnBridge);
		if (techno == NULL) techno = Get_Cell_Ptr()->Cell_Aircraft(IsOnBridge);
		if (techno == NULL) techno = Get_Cell_Ptr()->Cell_Building();
	} else {
		techno = Get_Cell_Ptr()->Cell_Building();
		if (techno == NULL) techno = Get_Cell_Ptr()->Cell_Aircraft(IsOnBridge);
		if (techno == NULL) techno = Get_Cell_Ptr()->Cell_Unit(IsOnBridge);
	}

	TechnoClass * on_target_cell = NULL;
	if (NavCom != NULL && NavCom->RTTI == RTTI_CELL) {
		CellClass * cellptr = &Map[NavCom->Center_Coord()];
		if (Class->IsVehicleThief) {
			on_target_cell = cellptr->Cell_Unit(true);
			if (on_target_cell == NULL) on_target_cell = cellptr->Cell_Aircraft(true);
			if (on_target_cell == NULL) on_target_cell = cellptr->Cell_Building();
		} else {
			on_target_cell = cellptr->Cell_Building();
			if (on_target_cell == NULL) on_target_cell = cellptr->Cell_Aircraft(true);
			if (on_target_cell == NULL) on_target_cell = cellptr->Cell_Unit(true);
		}
	}

	// A soldier on the eaten mission is ground up by the structure it reaches, ally or not (InfantryClass::UpdatePosition, 0x519746).
	if (Mission == MISSION_EATEN && techno != NULL && techno->RTTI == RTTI_BUILDING && (NavCom == techno || TarCom == techno)
		&& ((BuildingClass *)techno)->Class->IsGrinding && techno == Get_Cell_Ptr()->Cell_Building() && Grinder_Takes(*(BuildingClass *)techno, *this)) {
		if (techno->Tag) {
			techno->Tag->Spring(TEVENT_PLAYER_ENTERED, this);
		}
		((BuildingClass *)techno)->Grind(this);
		return(true);
	}

	if (Mission == MISSION_ENTER && techno != NULL && (NavCom == techno || TarCom == techno || on_target_cell != NULL && techno == on_target_cell)) {
		if (techno->Tag) {
			techno->Tag->Spring(TEVENT_PLAYER_ENTERED, this);
		}
		if (techno->RTTI == RTTI_BUILDING) {
			// A grinder takes the soldier in for good.
			if (((BuildingClass *)techno)->Class->IsGrinding && techno == Get_Cell_Ptr()->Cell_Building() && House->Is_Ally(techno) && Grinder_Takes(*(BuildingClass *)techno, *this)) {
				((BuildingClass *)techno)->Grind(this);
				return(true);
			}
			if (((BuildingClass *)techno)->Class->Absorbs_Infantry() && techno == Get_Cell_Ptr()->Cell_Building()) {
				if (((BuildingClass *)techno)->Can_Absorb(this)) {
					Set_Ref(this, NavCom, NULL);
					ArchiveTarget = NULL;
					((BuildingClass *)techno)->Absorb(this);
				} else {
					Assign_Destination(NULL);
					Scatter(COORD_NONE, true);
				}
				return(true);
			}
			if (techno == Get_Cell_Ptr()->Cell_Building() && Transmit_Message(RADIO_IM_IN) == RADIO_ROGER) {
				Limbo();
				Transmit_Message(RADIO_HELLO, techno);
				techno->Cargo.Attach(this);
				Set_Ref(this, NavCom, NULL);
				return(true);
			}
		} else {
			if (Get_Cell() == techno->Get_Cell() && techno == NavCom) {
				if (Transmit_Message(RADIO_CAN_LOAD, techno) == RADIO_ROGER) {
					ArchiveTarget = NULL;
					Board_Transport(techno);
				} else {
					Assign_Destination(NULL);
					Assign_Mission(MISSION_GUARD);
					Scatter(COORD_NONE, true, true);
				}
				return(true);
			}
		}
	}
	return(false);
}


bool InfantryClass::Sabotage_Arrival(CellClass * cellptr)
{
	/*
	**	If the infantry unit is entering a cell that contains the building it is trying to
	**	sabotage, then sabotage it.
	*/
	if (Mission == MISSION_SABOTAGE) {
		BuildingClass * building = cellptr->Cell_Building();
		if (building != NULL && building == NavCom) {
			if (!building->Class->Can_Plant_C4()) {
				Assign_Target(NULL);
				Assign_Destination(NULL);
				Enter_Idle_Mode();
				return(true);
			}
			if (building->Tag) {
				building->Tag->Spring(TEVENT_PLAYER_ENTERED, this);
			}
			if (building->Mission != MISSION_DECONSTRUCTION && !building->Is_Iron_Curtained()) {
				// A building that already carries a C4 keeps its timer and planter, so this infantry only re-arms and runs (0x51A550).
				if (building->IsC4Applied) {
					Assign_Destination(NULL);
					Arm = Rearm_Delay(true);
					Scatter(building->Center_Coord(), true, true);	// RUN AWAY!
					return(true);
				}
				building->IsGoingToBlow = true;
				building->IsC4Applied = true;
				building->Clicked_As_Target((Rule->C4Delay * TICKS_PER_MINUTE) / 2);
				building->CountDown = Rule->C4Delay * TICKS_PER_MINUTE;
				Set_Ref(building, building->WhomToRepay, this);
			}
			Set_Ref(this, NavCom, NULL);
			Do_Uncloak();
			Arm = Rearm_Delay(true);
			// gamemd calls InfantryClass::Ignite (0x51D0D0) here; Scatter chooses the cell differently.
			Scatter(building->Center_Coord(), true, true);	// RUN AWAY!
			return(true);
		} else {
			if (&Map[Center_Coord()] == NavCom) {
				Explosion_Damage(PositionCoord, Rule->BridgeStrength, this, Rule->C4Warhead);

				Stop_Driver();
				Scatter(Adjacent_Cell(PositionCoord, (FacingType)PrimaryFacing.Current().As_Dir8()), true, true);
				Assign_Mission(MISSION_MOVE);

				if (NavCom == NULL || Map[NavCom->Center_Coord()].Land_Type() == LAND_WATER) {
					Mark(MARK_DOWN);		// Needed only so that Tanya will get destroyed by the explosion.
				}
				Explosion_Damage(PositionCoord, Rule->BridgeStrength, NULL, Rule->C4Warhead);
				Explosion_Damage(PositionCoord, Rule->BridgeStrength, NULL, Rule->C4Warhead);
				if (!IsActive) {
					return(true);
				}

				Mark(MARK_DOWN);
			}
		}
	}
	return(false);
}


void InfantryClass::Release_Tether(CellClass * cellptr)
{
	/*
	**	If this unit is on a teather, then cut it at this time so that
	**	the "parent" unit is free to proceed. Note that the parent
	**	unit might actually be a building.
	*/
	if (IsTethered) {
		Transmit_Message(RADIO_UNLOADED);

		/*
		**	Special voice play.
		*/
		if (Class->VoiceComment.Count() > 1) {
			Unit_Voice_Effect((VocType)Class->VoiceComment[1], PositionCoord);
		}

		/*
		**	If the cell is now full of infantry, tell them all to scatter
		**	in order to make room for more.
		*/
		if (IsOnBridge) {
			if ((cellptr->BridgeFlag.Composite & 0x01C) == 0x01C) {
				cellptr->Incoming(COORD_NONE, true, true, true);
			}
		} else {
			if ((cellptr->Flag.Composite & 0x01C) == 0x01C) {
				cellptr->Incoming(COORD_NONE, true, true, false);
			}
		}
	}
}


void InfantryClass::Settle_Into_Cell(void)
{
	/*
	**	When the infantry reaches the center of the cell, it may begin a new mission.
	*/
	if (MissionQueue == MISSION_NONE && NavCom == NULL && TarCom == NULL && !In_Radio_Contact()) {
		Enter_Idle_Mode();
	}
	Commence();

	if (IsPlanningToLook) {
		IsPlanningToLook = false;
		Look(false);
	} else {
		Look(true);
	}
}


bool InfantryClass::Take_Cell_Hazard_Damage(void)
{
	/*
	**	If after all is said and done, the unit finishes its move on an impassable cell, then
	**	it must presume that it is in the case of a unit driving onto a bridge that blows up
	**	before the unit completes it's move. In such a case the unit should have been destroyed
	**	anyway, so blow it up now.
	*/
	CellClass * cellptr = &Map[Get_Coord()];
	LandType land = cellptr->Land_Type();
	if (!Locomotion->Is_Moving() && !Class->IsBomber && !Has_Ability(ABILITY_C4) && (land == LAND_ROCK || land == LAND_WATER) && Ground[land].Cost[Class->Speed] == 0 && (!IsOnBridge || !cellptr->IsUnderBridge)) {
		int damage = Strength;
		Take_Damage(damage, 0, Rule->C4Warhead, NULL, true);
		return(true);
	}

	/*
	**	Standing on tiberium does not hurt. gamemd's arrival code (0x519630) ends with the land check
	**	above, and nothing in it reads TiberiumProof, which the type only loads and checksums.
	*/
	return(false);
}


/***********************************************************************************************
 * InfantryClass::Detach -- Removes the specified target from targeting computer.              *
 *                                                                                             *
 *    This is a support routine that removes the target specified from any targeting or        *
 *    navigation computers. When a target is destroyed or removed from the game system,        *
 *    the target must be removed from any tracking systems of the other units. This routine    *
 *    handles removal for infantry units.                                                      *
 *                                                                                             *
 * INPUT:   target   -- The target to remove from the infantry unit's tracking systems.        *
 *                                                                                             *
 *          all      -- Is the target going away for good as opposed to just cloaking/hiding?  *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/08/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void InfantryClass::Detach(AbstractClass const * target, bool all)
{
	BASECLASS::Detach(target, all);
	if (Class == target) {
		Class = NULL;
	}
}


/***********************************************************************************************
 * InfantryClass::Assign_Destination -- Gives the infantry a movement destination.             *
 *                                                                                             *
 *    This routine updates the infantry's navigation computer so that the infantry will        *
 *    travel to the destination target specified.                                              *
 *                                                                                             *
 * INPUT:   target   -- The target to have the infantry unit move to.                          *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/08/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void InfantryClass::Assign_Destination(AbstractClass * target, bool immediate)
{
	// A human player's dug-in soldier stays put, as InfantryClass::SetDestination (0x51AA40) does.
	if (House->Is_Human_Player() && Is_Deployed()) {
		return;
	}

	// A jumpjet soldier ignores a destination on its own cell (InfantryClass::SetDestination, 0x51AA40).
	if (Class->IsJumpJet && target != NULL && target->Center_Coord().As_Cell() == Get_Cell()) {
		return;
	}

	// A new destination ends a DirectRocker link on both units (InfantryClass::SetDestination, 0x51AA40).
	Clear_Direct_Rocker_Link();

	/*
	**	Special flag so that infantry will start heading in the right direction immediately.
	*/
	if (Locomotion->Is_Moving() && target != NULL && Map[Center_Coord()].Is_Clear_To_Move(Class->Speed, true, false)) {
		if (Class->IsJumpJet || CurrentMission != MISSION_ATTACK || NavCom != target) {
			Stop_Driver();
		}
	}

	/*
	**	When telling an infantry soldier to move to a location twice, then this
	**	means that movement is more important than safety. Get up and run!
	*/
	if (House->Is_Human_Player() && target != NULL && NavCom == target && IsProne && !Class->IsFraidyCat && !Class->IsCyborg) {
		Do_Action(DO_GET_UP);
	}

	/*
	**	Handle entry logic here.
	*/
	if (Mission == MISSION_ENTER || MissionQueue == MISSION_ENTER) {

		/*
		**	If not already in radio contact (presumed with the transport), then
		**	either try to establish contact if allowed, or just move close and
		**	wait until radio contact can be established.
		*/
		if (!In_Radio_Contact()) {
			TechnoClass * techno = Dynamic_Cast<TechnoClass *>(target);

			if (techno != NULL) {

				/*
				**	Determine if the transport is already in radio contact. If so, then just move
				**	toward the transport and try to establish contact at a later time.
				*/
				if (techno->In_Radio_Contact()) {
// TCTCTC -- call for an update from the transport to get a good rendezvous position.

					if (techno->RTTI == RTTI_BUILDING || (techno->RTTI == RTTI_UNIT && static_cast<UnitClass *>(techno)->Queues_Up_To_Enter())) {
						// Remembered as the structure or transport to move next to and enter later (QueueUpToEnter in gamemd, 0x51AA40).
						Set_Ref(this, NearbyObject, techno);
						ArchiveTarget = NULL;
						target = NULL;
					} else {
						ArchiveTarget = target;
					}
				} else {
					if (Transmit_Message(RADIO_HELLO, techno) == RADIO_ROGER) {
						if (Transmit_Message(RADIO_DOCKING) != RADIO_ROGER) {
							Transmit_Message(RADIO_OVER_OUT);
						} //else {
							//BG: keep retransmitted navcom from radio-move-here.
							//return;
						//}
					}
				}
			}
		} else {
			Path[0] = FACING_NONE;
		}
	} else {
		Path[0] = FACING_NONE;
	}

	if (target != NULL && Class->IsJumpJet && Locomotion->Is_Moving()) {
		ClassID const clsid = Locomotion_Class_ID(Locomotion.get());
		if (clsid == ClassID_WalkLocomotion) {
			Referrer_Added(this, target);
			NavQueue.Add_Head(target);
			target = Get_Target_Cell_Ptr();
			if (target != NULL && ((CellClass *)target)->IsUnderBridge) {
				target = NULL;
			}
		}
	}

	if (Class->IsJumpJet && target != NULL && !Locomotion->Is_Moving()) {
		// A HoverAttack soldier, such as the Rocketeer, never walks (InfantryClass::SetDestination, 0x51AFA5).
		bool const should_fly = Class->IsHoverAttack || Should_JumpJet_Fly(Destination_Coord().As_Cell(), target->Center_Coord().As_Cell());
		if (Is_JumpJet()) {
			if (!should_fly) {
				IPiggyback * piggy = Piggyback_Of(Locomotion.get());
				if (piggy != NULL) {
					if (piggy->Is_Piggybacking() && piggy->Is_Ok_To_End()) {
						Locomotion = piggy->End_Piggyback();
					}
				}
				std::unique_ptr<ILocomotion> walk = Create_Locomotor(ClassID_WalkLocomotion);
				walk->Link_To_Object(this);
				piggy = Piggyback_Of(walk.get());
				if (piggy != NULL) {
					piggy->Begin_Piggyback(Locomotion);
					Locomotion = std::move(walk);
				}
			}
		} else {
			if (should_fly) {
				IPiggyback * piggy = Piggyback_Of(Locomotion.get());
				if (piggy != NULL) {
					if (piggy->Is_Piggybacking() && piggy->Is_Ok_To_End()) {
						Locomotion = piggy->End_Piggyback();
					}
				}
			}
		}
	}

	BASECLASS::Assign_Destination(target, immediate);
}


/***********************************************************************************************
 * InfantryClass::Assign_Target -- Gives the infantry a combat target.                         *
 *                                                                                             *
 *    This routine will update the infantry's targeting computer so that it will try to        *
 *    attack the target specified. This might result in it moving to be within range and thus  *
 *    also cause adjustment of the navigation computer.                                        *
 *                                                                                             *
 * INPUT:   target   -- The target that this infantry should attack.                           *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/08/1994 JLB : Created.                                                                 *
 *   06/30/1995 JLB : Tries to capture target if possible.                                     *
 *=============================================================================================*/
void InfantryClass::Assign_Target(AbstractClass * target)
{
	Sync_Record_Target(*this, target, (uintptr_t)_ReturnAddress());

	if (target != TarCom && Strength > 0) {
		IsFiring = false;
		// A FireOnce shot with FireOnce.ResetSequence=no plays its sequence to the end (Phobos).
		if (target == NULL && FiringState.IsSequenceKept) {
			AUTOTEST_LOG("sequence of %s goes on after its shot\n", Class->Name());
		} else if (IsProne) {
			Do_Action(DO_PRONE);
		} else {
			Do_Action(DO_STAND_READY);
		}
		FiringState.IsSequenceKept = false;
	}

	// Changing the target ends a DirectRocker link on both units (InfantryClass::SetTarget, 0x51B1F0).
	if (target != TarCom) {
		Clear_Direct_Rocker_Link();
	}

	// A dug-in soldier that cannot fire while deployed keeps its target whatever it is told, null included
	// (InfantryClass::SetTarget, 0x51B1F0).
	if (Is_Deployed() && !Class->IsDeployFire) {
		return;
	}

	Path[0] = FACING_NONE;
	BASECLASS::Assign_Target(target);

	/*
	**	If this infantry can infiltrate, then also assign its destination to the target
	**	specified. A spy checks the building's Spyable flag rather than Capturable. A weapon
	**	does not stop the assignment (gamemd InfantryClass::SetTarget, 0x51B1F0).
	*/
	if (NavCom == NULL && Class->IsCapture) {
		if (target != NULL && target->RTTI == RTTI_BUILDING) {
			BuildingClass const * building = (BuildingClass const *)target;
			if (Can_Infiltrate(building)) {
				Assign_Destination(target);
			}
		}
	}
}


/// <summary>
/// Handles the infantry traveling through a subterranean tunnel.
/// This routine walks the soldier along the tube it entered, following the tube's own
/// path and sinking or rising with it along the way. When the far mouth is reached the
/// infantry is set back down on the map, marked down into its cell, and given a per
/// cell process so that it rejoins the world properly. Anything standing in the way of
/// the exit is told to scatter first.
/// </summary>
void InfantryClass::Tunnel_AI(void)
{
	bool finished = Tubes[CurrentTube]->Dirs[CurrentTubeDir] == FACING_NONE;
	if (!finished) {
		int distance = Distance(LastTubeCoord);
		TubeClass * tube = Tubes[CurrentTube];
		DirType facing;
		DirType direction = facing.Direction(Center_Coord(), LastTubeCoord);
		int speed = Class->MaxSpeed;

		int height_step;
		{
			Cell tube_cell = tube->Exit;
			Coord exit(tube_cell);
			tube_cell = tube->Enter;
			Coord enter(tube_cell);
			height_step = tube->Count;
			height_step = (Map.Get_Height_GL(exit) - Map.Get_Height_GL(enter)) / height_step;
		}

		if (distance <= speed) {
			CurrentTubeDir++;
			FacingType tube_dir = tube->Dirs[CurrentTubeDir];
			finished = tube_dir == FACING_NONE;
			PositionCoord = LastTubeCoord;

			if (!finished) {
				Coord coord = Adjacent_Cell(LastTubeCoord, tube->Dirs[CurrentTubeDir]);
				LastTubeCoord = LastTubeCoord + ((TPoint2D<int> const &)Map[coord].Cell_Coord() - (TPoint2D<int> const &)Map[LastTubeCoord].Cell_Coord());
				LastTubeCoord.Z += height_step;

				DirType dir = DirType().Direction(Center_Coord(), LastTubeCoord);
				Coord new_coord = Move_Coord(PositionCoord, dir, speed - distance);
				double divisor;
				if (tube_dir % 2) {
					divisor = CELL_LEPTON_H * M_SQRT2;
				} else {
					divisor = CELL_LEPTON_H;
				}
				new_coord.Z += (speed - distance) / divisor * height_step;
				PositionCoord = new_coord;
				return;
			}
		} else {
			FacingType tube_dir = tube->Dirs[CurrentTubeDir];
			Coord new_coord = Move_Coord(Get_Coord(), direction, speed);
			double divisor;
			if (tube_dir % 2) {
				divisor = CELL_LEPTON_H * M_SQRT2;
			} else {
				divisor = CELL_LEPTON_H;
			}
			new_coord.Z += speed / divisor * height_step;
			PositionCoord = new_coord;
			return;
		}
	}

	if (finished) {
		CellClass * cellptr = &Map[Get_Coord()];
		if (Can_Enter_Cell(cellptr, FACING_NONE, 0) != MOVE_OK) {
			// A list of its own: a soldier who scatters may move to the head of the cell's chain, and two of them
			// who cannot get away would then follow each other for ever.
			for (ObjectClass * occupier : cellptr->Occupiers()) {
				if (occupier->RTTI == RTTI_UNIT || occupier->RTTI == RTTI_INFANTRY) {
					if (!((FootClass *)occupier)->Locomotion->Is_Moving()) {
						occupier->Scatter(Coord(0, 0, 0), true, true);
					}
				}
			}
			Set_Speed(0);
		} else {
			Coord spot = cellptr->Closest_Free_Spot(Get_Coord());
			spot.Z = Map.Get_Height_GL(spot);
			PositionCoord = spot;

			Locomotion->Force_Immediate_Destination(COORD_NONE);
			Locomotion->Stop_Movement_Animation();
			Mark(MARK_DOWN);
			Set_Occupy_Bit(Get_Coord());

			if (NavCom == cellptr) {
				Scatter(Coord(0, 0, 0), true, true);
			} else {
				Set_Speed(1);
			}
			CurrentTube = TUBE_NONE;
			IsPlanningToLook = true;
			Per_Cell_Process(PCP_END);
		}
	}
}


/***********************************************************************************************
 * InfantryClass::AI -- Handles the infantry non-graphic related AI processing.                *
 *                                                                                             *
 *    This routine is used to handle the non-graphic AI processing the infantry requires.      *
 *    Call this routine ONCE per game frame.                                                   *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/08/1994 JLB : Created.                                                                 *
 *   08/14/1996 JLB : Simplified.                                                              *
 *=============================================================================================*/
void InfantryClass::AI(void)
{
	if (Temporal_AI()) {
		return;
	}

	// A deployed soldier with an AreaFire deploy weapon keeps striking its own cell. A radiation-immune one, such as the
	// Desolator, targets its cell only through Do_Guard_Deploy, which waits for the radiation there to fall.
	if (IsActive && !IsInLimbo && TarCom == NULL && Is_Deployed() && Is_Area_Fire_Deployer() && !Class->IsImmuneToRadiation) {
		Assign_Target(&Map[Get_Cell()]);
	}

	if (CurrentTube >= 0) {
		Tunnel_AI();
		Update_Radar_Position();
		return;
	}

	/*
	**	Act on new orders if the unit is at a good position to do so.
	*/
	if (Ready_To_Commence()) {
		if (Mission == MISSION_NONE && MissionQueue == MISSION_NONE) Enter_Idle_Mode();
		Commence();
	}

	// Only a death sequence keeps a dead soldier at zero strength. gamemd's list is Die1 to Die5, WetDie1, WetDie2
	// and the air death sequences (InfantryClass::Update, 0x51BAB0); any other sequence resets the strength to 1.
	if (Strength <= 0 && !In_Death_Sequence()) {
		Strength = 1;
	}

	BASECLASS::AI();

	if (!IsActive) {
		return;
	}

	// Soldiers regain ammunition as vehicles do, which stock gamemd never lets them (Ares bug fix).
	Reload_Ammunition();

	if (!IsInLimbo && (Mission == MISSION_GUARD || Mission == MISSION_GUARD_AREA)) {
		BuildingClass *building = Map[(Coord const &)PositionCoord].Cell_Building();
		if (building != NULL) {

			if (!building->Class->IsInvisibleInGame) {
				bool scatter = false;
				if (building->Class->IsLaserFence) {
					scatter = !(building->LaserFenceFrame == 12 || building->LaserFenceFrame == 8);
				} else if (building->Class->IsFirestormWall) {
					if (building->House->FirestormDefenseActivated) {
						scatter = true;
					}
				} else {
					if (!(building->Class->IsGate && building->Is_Gate_Open())) {
						scatter = true;
					}
				}

				// A slave standing in its deployed miner's dock cell stays there (InfantryClass::Update, 0x51BD7F).
				if (scatter && SlaveOwner != NULL && building == SlaveOwner && SlaveOwner->SlaveManager.has_value() && SlaveOwner->SlaveManager->Is_Dock_Cell_For(this, Get_Cell_Ptr())) {
					scatter = false;
				}

				if (scatter) {
					Scatter(COORD_NONE, true, true);
				}
			}
		}
	}

	if (Locomotion->Is_Moving_Now() && HeightAGL > 0 && Class->SightRange > 0) {
		if (!LookTimer) {
			Look();
			LookTimer = TICKS_PER_SECOND;
		}
	}

	/*
	**	Infantry that are not on the ground should always be redrawn. Such is
	**	the case when they are parachuting to the ground.
	*/
	if (In_Which_Layer() != LAYER_GROUND) {
		Mark(MARK_CHANGE);
	}

	/*
	**	Special hack to make sure that if this infantry is in firing animation, but the
	**	stage class isn't set, then abort the firing flag.
	*/
	if (IsFiring && Fetch_Rate() == 0) {
		IsFiring = false;
		Do_Action(DO_STAND_READY);
	}

	/*
	**	Delete this unit if it finds itself off the edge of the map and it is in
	**	guard or other static mission mode.
	*/
	if (Edge_Of_World_AI()) {
		return;
	}

	if (Theft_AI()){
		return;
	}

	/*
	**	Act on new orders if the unit is at a good position to do so.
	*/
	if (Ready_To_Commence()) {
		if (Mission == MISSION_NONE && MissionQueue == MISSION_NONE) Enter_Idle_Mode();
		Commence();
	}

	/*
	**	Handle any infantry fear logic or related actions.
	*/
	Fear_AI();

	/*
	**	Special victory dance action.
	*/
	if (NavCom == NULL && !IsProne && IsStoked && Comment == 0) {
		IsStoked = false;
		//Do_Action(Percent_Chance(50) ? DO_GESTURE1 : DO_GESTURE2);
	}

	/*
	**	Determine if this infantry unit should fire off an
	**	attack or not.
	*/
	Firing_AI();

	if (!IsActive) {
		return;
	}

	/*
	**	Handle the completion of the animation sequence.
	*/
	Doing_AI();

	if (!IsActive) {
		return;
	}

	/*
	**	Perform movement operations at this time.
	*/
	Movement_AI();
}


static bool Is_Strange_For_Thief(ObjectClass const * obj)
{
	if (obj->RTTI == RTTI_BUILDING) {
		BuildingTypeClass const * btype = ((BuildingClass const *)obj)->Class;
		return(btype->UndeploysInto != NULL && btype->Width() == 1 && btype->Height() == 1);
	}
	return(obj->Considered_Vehicle());
}


/***********************************************************************************************
 * InfantryClass::Can_Enter_Cell -- Determines if the infantry can enter the cell specified.   *
 *                                                                                             *
 *    This routine is used to examine the cell specified and determine if the infantry is      *
 *    allowed to enter it. It is used by the path finding algorithm.                           *
 *                                                                                             *
 * INPUT:   cell  -- The cell to examine.                                                      *
 *                                                                                             *
 * OUTPUT:  Returns the type of blockage in the cell.                                          *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/01/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
MoveType InfantryClass::Can_Enter_Cell(CellClass const * cellptr, FacingType dir, int cell_height, CellClass const * adj_cellptr, bool) const
{
	/*
	**	If we are moving into an illegal cell, then we can't do that.
	*/
	//if ((unsigned)cell >= MAP_CELL_TOTAL) return(MOVE_NO);

	if (Flies_Over_Cells()) {
		return(MOVE_OK);
	}

	bool isbridge = cellptr->IsUnderBridge && (cell_height == -1 || abs(cell_height - cellptr->Height) > 1);
	TubeClass *tube = cellptr->Get_Tunnel();

	if (dir == FACING_COUNT) {
		if (tube != NULL && Cell(tube->Exit) != Cell(tube->Enter)) {
			return(MOVE_OK);
		}
		return(MOVE_NO);
	}

	if (Tunnel_Blocks_Entry(cellptr, dir, tube)) {
		return(MOVE_NO);
	}

	if (cell_height - cellptr->Height > FREE_DROP_LEVELS) {
		return(MOVE_OK);
	}

	if (Can_Reach(cellptr, dir, cell_height, isbridge, adj_cellptr) == MOVE_NO) {
		return(MOVE_NO);
	}

	/*
	**	If moving off the edge of the map, then consider that an illegal move.
	*/
	if (IsLocked && !ScenarioInit && !Map.In_Local_Radar(cellptr) && !Is_Allowed_To_Leave_Map()) {
		return(MOVE_NO);
	}

	return(Occupied_Cell_Verdict(cellptr, cell_height, isbridge));
}


/// <summary>
/// Gives the part of the Can_Enter_Cell verdict that reads what stands in the cell, the ground included. The
/// levels, the tunnels and the edge of the map have to allow the step already.
/// </summary>
/// <param name="cell_height">The height the soldier enters at, or -1 when it is not known.</param>
/// <param name="isbridge">Does the step lead onto the bridge deck over the cell?</param>
MoveType InfantryClass::Occupied_Cell_Verdict(CellClass const * cellptr, int cell_height, bool isbridge) const
{
	unsigned char flag = cellptr->Flag.Composite;
	HousesType inftype = cellptr->InfType;
	bool vehicleflag = cellptr->Flag.Occupy.Vehicle;
	if (cell_height != -1 && cellptr->IsUnderBridge && cell_height == cellptr->Height + BRIDGE_CELL_HEIGHT) {
		flag = cellptr->BridgeFlag.Composite;
		inftype = cellptr->BridgeInfType;
		vehicleflag = cellptr->BridgeFlag.Occupy.Vehicle;
	}

	MoveType retval = MOVE_OK;

	if (Overlay_Blocks_Entry(cellptr, retval)) {
		return(MOVE_NO);
	}

	/*
	**	Loop through all of the objects in the square setting a bit
	**	for how they affect movement.
	*/
	int trynum = 0;
	MissionType const mission = Get_Mission();
	ObjectClass * obj = cellptr->Cell_Occupier(isbridge);
	while (obj != NULL) {

		if (obj != (ObjectClass *)this) {

			// A parasite whose victim shares this cell lets the infantry through.
			if (ParasiteImUsing.has_value() && ParasiteImUsing->Victim != NULL && ParasiteImUsing->Victim->Get_Cell() == obj->Get_Cell()) {
				return(MOVE_OK);
			}

			// A slave may share its deployed miner's dock cell with the miner, which then does not block it as a vehicle.
			if (SlaveOwner != NULL && SlaveOwner->SlaveManager.has_value() && obj == SlaveOwner && SlaveOwner->SlaveManager->Is_Dock_Cell_For(this, cellptr)) {
				vehicleflag = false;
				obj = obj->Next;
				continue;
			}

			TechnoClass * techno = Dynamic_Cast<TechnoClass *>(obj);
			bool skip = false;
			std::optional<MoveType> verdict = Mission_Destination_Verdict(obj, techno, cellptr, mission, isbridge, skip);
			if (verdict) {
				return(*verdict);
			}
			if (skip) {
				obj = obj->Next;
				continue;
			}

			/*
			**	Guard area should not allow the guarding unit to enter the cell with the
			**	guarded unit.
			*/
			//if (Mission == MISSION_GUARD_AREA && ArchiveTarget == obj && Is_Target_Unit(ArchiveTarget)) {
			if (Mission == MISSION_GUARD_AREA && ArchiveTarget == obj && ArchiveTarget->RTTI == RTTI_UNIT) {
				return(MOVE_NO);
			}

			if (NavCom == obj && Is_Vehicle_Captor(obj) && Is_Strange_For_Thief(obj) && !obj->TClass->IsTrain) {
				return(MOVE_OK);
			}

			if (obj->RTTI == RTTI_BUILDING) {
				verdict = Special_Building_Verdict(obj, retval, skip);
				if (verdict) {
					return(*verdict);
				}
				if (skip) {
					obj = obj->Next;
					continue;
				}
			}

			verdict = Occupant_Verdict(obj, techno, retval, trynum);
			if (verdict) {
				return(*verdict);
			}
		}

		/*
		**	Move to next object in chain.
		*/
		obj = obj->Next;
	}

	/*
	**	If foot soldiers cannot travel on the cell -- consider it impassable.
	*/
	if (/*retval == MOVE_OK &&*/ !IsTethered && !isbridge && Ground[cellptr->Land_Type()].Cost[Class->Speed] == 0) {

#ifdef OBSOLETE
		/*
		** Special case - if it's an engineer, and the cell under consideration
		** is his NavCom, and his mission is mission_capture, then he's most
		** likely moving to his final destination to repair a bridge, so we
		** should let him.
		*/
		if (*this == INFANTRY_RENOVATOR && Is_Target_Cell(TarCom) && (cell == ::As_Cell(NavCom)) && (cellptr->TType == TEMPLATE_BRIDGE1D || cellptr->TType == TEMPLATE_BRIDGE2D || (cellptr->TType >= TEMPLATE_BRIDGE_1C && cellptr->TType <= TEMPLATE_BRIDGE_3E) ) ) {
			return(MOVE_OK);
		}
#endif
		return(MOVE_NO);
	}

	/*
	**	if a unit has the cell reserved then we just can't go in there.
	*/
	if (retval == MOVE_OK && vehicleflag) {
		return(MOVE_MOVING_BLOCK);
	}

	/*
	**	if a block of infantry has the cell reserved then there are two
	**	possibilities...
	*/
	if (inftype != HOUSE_NONE) {
		if (House->Is_Ally(inftype)) {
			if ((flag & 0x1C) == 0x1C) {
				if (retval < MOVE_MOVING_BLOCK) {
					if (trynum == 3) {
						retval = MOVE_TEMP;
					} else {
						retval = MOVE_MOVING_BLOCK;
					}
				}
			}
		} else {
			if (Combat_Damage() > 0) {
				if (retval < MOVE_DESTROYABLE) {
					retval = MOVE_DESTROYABLE;
				}
			} else {
				return(MOVE_NO);
			}
		}
	}

	/*
	**	If it is still ok to move the infantry, then perform the last check
	**	to see if the cell is already full of infantry.
	*/
	if (retval == MOVE_OK && (flag & 0x1C) == 0x1C) {
		return(MOVE_NO);
	}

	/*
	**	Return with the most severe reason why this cell would be impassable.
	*/
	return(retval);
}


bool InfantryClass::Overlay_Blocks_Entry(CellClass const * cellptr, MoveType & retval) const
{
	/*
	**	Walls are considered impassable for infantry UNLESS the wall has a hole
	**	in it.
	*/
	if (cellptr->Overlay != OVERLAY_NONE) {
		OverlayTypeClass const & otype = *OverlayTypes[cellptr->Overlay];

		if (otype.IsCrate && !House->Is_Human_Player()) {
			return(true);
		}

		if (otype.IsWall) {
			if ((cellptr->OverlayData / 16) != otype.DamageLevels) {

				/*
				**	If the wall can be destroyed, then return this fact instead of
				**	a complete failure to enter.
				*/
				if (Is_Weapon_Equipped() && Weapon_For_Wall(*this, otype, PrimaryWeapon)->Is_Wall_Destroyer()) {
					if (House->Is_Ally(cellptr->Owner)) {
						retval = MOVE_FRIENDLY_DESTROYABLE;
					} else {
						retval = MOVE_DESTROYABLE;
					}
				} else {
					return(true);
				}
			}
		}

	}
	return(false);
}


std::optional<MoveType> InfantryClass::Mission_Destination_Verdict(ObjectClass * obj, TechnoClass * techno, CellClass const * cellptr, MissionType mission, bool isbridge, bool & skip) const
{
	bool const warping_out = techno != NULL && techno->IsBeingWarpedOut;

	// A mission that enters, captures, sabotages, or is carried out by an engineer may pass
	// its destination and the building beside it.
	bool const mission_ok = !warping_out && (mission == MISSION_ENTER || mission == MISSION_CAPTURE || mission == MISSION_EATEN
		|| (mission == MISSION_SABOTAGE && Class->IsBomber)
		|| ((mission == MISSION_GUARD_AREA || mission == MISSION_PATROL || mission == MISSION_GUARD) && Class->IsEngineer));
	if (mission_ok) {
		if (obj == NavCom || &Map[(Coord const &)obj->PositionCoord] == NavCom || obj == TarCom) {
			if (techno != NULL && techno->Is_Iron_Curtained()) {
				return(MOVE_NO);
			}
			if (!IsTethered && !isbridge && Ground[cellptr->Land_Type()].Cost[Class->Speed] == 0) {
				return(MOVE_NO);
			}
			return(MOVE_OK);
		}

		BuildingClass *building = cellptr->Cell_Building();
		if (building != NULL && obj != building && (building == NavCom || &Map[building->Center_Coord()] == NavCom || building == TarCom)) {
			skip = true;
			return(std::nullopt);
		}
	}
	return(std::nullopt);
}


std::optional<MoveType> InfantryClass::Special_Building_Verdict(ObjectClass * obj, MoveType & retval, bool & skip) const
{
	BuildingClass * building = (BuildingClass *)obj;
	if (building->Class->IsInvisibleInGame || building->Class->IsPassable) {
		skip = true;
		return(std::nullopt);
	}

	if (std::optional<MoveType> fence = Fence_Wall_Verdict(building, skip); fence || skip) {
		return(fence);
	}

	if (building->Class->IsGate) {
		if (!building->Is_Gate_Open()) {
			if (building->House->Is_Ally(House)) {
				if (retval < MOVE_CLOSED_GATE) {
					retval = MOVE_CLOSED_GATE;
				}
			} else {
				if (!Is_Weapon_Equipped()) {
					return(MOVE_NO);
				}
				if (retval < MOVE_DESTROYABLE) {
					retval = MOVE_DESTROYABLE;
				}
			}
		}
		skip = true;
		return(std::nullopt);
	}
	return(std::nullopt);
}


std::optional<MoveType> InfantryClass::Occupant_Verdict(ObjectClass * obj, TechnoClass * techno, MoveType & retval, int & trynum) const
{
	/*
	**	Special case check so that a landed aircraft that is in radio contact, will not block
	**	a capture attempt. It is presumed that this case happens when a helicopter is landed
	**	at a helipad.
	*/
//			if ((Mission != MISSION_CAPTURE && Mission != MISSION_SABOTAGE) || obj->What_Am_I() != RTTI_AIRCRAFT || !((AircraftClass *)obj)->In_Radio_Contact()) {

		/*
		**	Special check to always allow entry into the building that this infantry
		**	is trying to capture.
		*/
//				if (obj->What_Am_I() == RTTI_BUILDING || obj->What_Am_I() == RTTI_AIRCRAFT || obj->What_Am_I() == RTTI_UNIT) {
//					if ((Mission == MISSION_CAPTURE || Mission == MISSION_SABOTAGE) && (obj == NavCom || obj == TarCom)) {
//						return(MOVE_OK);
//					}
//				}

		/*
		**	Special check to always allow entry into the building that this infantry
		**	is trying to capture.
		*/
		if (Mission == MISSION_ENTER && obj == NavCom && IsTethered) {
			return(MOVE_OK);
		}

		/*
		**	Allied objects block movement using different rules than for enemy
		**	objects.
		*/
		if (House->Is_Ally(obj) || ScenarioInit) {
			switch ((RTTIType)obj->RTTI) {

				/*
				**	A unit blocks as either a moving blockage or a stationary temp blockage.
				**	This depends on whether the unit is currently moving or not.
				*/
				case RTTI_UNIT:
					if (((UnitClass *)obj)->Locomotion->Is_Moving() || ((UnitClass *)obj)->NavCom != NULL) {
						if (((UnitClass *)obj)->IsOccupyingCell || ((UnitClass *)obj)->Locomotion->Will_Jump_Tracks()) {
							if (retval < MOVE_MOVING_BLOCK) retval = MOVE_MOVING_BLOCK;
						}
					} else {
						if (retval < MOVE_TEMP) retval = MOVE_TEMP;
					}
					break;

				/*
				**	Aircraft and buildings always block movement. If for some reason there is an
				**	allied terrain object, that blocks movement as well.
				*/
				//case RTTI_TERRAIN:
				case RTTI_AIRCRAFT:
				case RTTI_BUILDING:
					return(MOVE_NO);

				case RTTI_INFANTRY:
					if (!((InfantryClass *)obj)->Locomotion->Is_Moving()) {
						trynum++;
					}
					break;

				case RTTI_TERRAIN:
				default:
					break;
			}

		} else {

			/*
			**	Cloaked enemy objects are not considered if this is a Find_Path()
			**	call.
			*/
			if (techno == NULL || techno->Cloak != CLOAKED) {

				RTTIType rtti = obj->RTTI;

				/*
				**	Any non-allied blockage is considered impassible if the infantry
				**	is not equipped with a weapon.
				*/
				if (Combat_Damage() <= 0 && rtti != RTTI_TERRAIN) return(MOVE_NO);

				/*
				**	Some kinds of terrain are considered destroyable if the infantry is equipped
				**	with the weapon that can destroy it. Otherwise, the terrain is considered
				**	impassable.
				*/
				switch (rtti) {
					case RTTI_TERRAIN:
#ifdef OBSOLETE
						if (((TerrainClass *)obj)->Class->Armor == ARMOR_WOOD &&
								Class->PrimaryWeapon->WarheadPtr->IsWoodDestroyer) {

							if (retval < MOVE_DESTROYABLE) retval = MOVE_DESTROYABLE;
						} else {
							return(MOVE_NO);
						}
						break;
#else
						break;
#endif
					case RTTI_INFANTRY:
						if (((InfantryClass *)obj)->Is_Disguised_As(House)) {
							retval = MOVE_TEMP;
						}
						break;

					case RTTI_BUILDING:
						if (((BuildingClass *)obj)->Class->IsBridgeRepairHut) {
							return(MOVE_NO);
						}
						if (retval < MOVE_DESTROYABLE) retval = MOVE_DESTROYABLE;
						break;

					default:
						if (retval < MOVE_DESTROYABLE) retval = MOVE_DESTROYABLE;
						break;
				}
			} else {
				if (retval < MOVE_CLOAK) retval = MOVE_CLOAK;
			}
		}
//			}
	return(std::nullopt);
}


/***********************************************************************************************
 * InfantryClass::Can_Fire -- Can the infantry fire its weapon?                                *
 *                                                                                             *
 *    Determines if the infantry unit can fire on the target. If it can't fire, then the       *
 *    reason why is returned.                                                                  *
 *                                                                                             *
 * INPUT:   target   -- The target to determine if the infantry can fire upon.                 *
 *                                                                                             *
 * OUTPUT:  Returns the fire error type that indicates if the infantry can fire and if it      *
 *          can't, why not.                                                                    *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/01/1994 JLB : Created.                                                                 *
 *   06/27/1995 JLB : Flame thrower can fire while prone now.                                  *
 *=============================================================================================*/
FireErrorType InfantryClass::Can_Fire(AbstractClass * target, int which) const
{
	// A soldier in a death sequence cannot fire (InfantryClass::GetFireError, 0x51C8B0, error 6).
	if (In_Death_Sequence()) {
		return(FIRE_CANT);
	}

	// A healer refuses a patient it cannot mend and one that is already whole, so that it
	// does not stand over a finished target healing it forever.
	if (Combat_Damage() < 0) {
		TechnoClass const * targ = Dynamic_Cast<TechnoClass const *>((AbstractClass const *)target);
		if (!Can_Heal(targ) || targ->HealthRatio >= Rule->ConditionGreen) {
			return(FIRE_ILLEGAL);
		}
	}

	// A Pushy soldier cannot fire at a unit that is linked to a different unit (InfantryClass::GetFireError, 0x51C8B0).
	if (Is_Target_Unit(target) && TClass->IsPushy) {
		FootClass const * victim = (FootClass const *)target;
		if (victim->DirectRockerLinkedUnit != NULL && victim->DirectRockerLinkedUnit != this) {
			return(FIRE_ILLEGAL);
		}
	}

	// The base checks come first, as InfantryClass::GetFireError (0x51C8B0) does, so a cloaked soldier that moves gets FIRE_CLOAKED.
	FireErrorType const base = BASECLASS::Can_Fire(target, which);
	if (base != FIRE_OK) {
		return(base);
	}

	/*
	**	If this unit cannot fire while moving, then bail.
	*/
	if (Speed > 0.1 || (NavCom != NULL && Doing != DO_NOTHING && !MasterDoControls[Doing].Interrupt)) {
		return(FIRE_MOVING);
	}

	// A JumpJetTurn soldier holds its fire while its jumpjet locomotor is in transit (InfantryClass::GetFireError, 0x51C8B0).
	if (Is_JumpJet() && Class->IsJumpJetTurn && Locomotion->Is_Moving_Now()) {
		return(FIRE_MOVING);
	}

	WeaponTypeClass const * weapon = Get_Class_Weapon_Data(which)->Weapon;
	if (weapon != NULL && weapon->UseFireParticles && NavCom != NULL) {
		return(FIRE_MOVING);
	}

	FireErrorType error = Locomotion->Can_Fire();
	if (error) {
		return(error);
	}

	return(FIRE_OK);
}


/// <summary>
/// Is the soldier playing one of the sequences that end in its death?
/// </summary>
bool InfantryClass::In_Death_Sequence(void) const
{
	switch (Doing) {
		case DO_GUN_DEATH:
		case DO_EXPLOSION_DEATH:
		case DO_EXPLOSION2_DEATH:
		case DO_GRENADE_DEATH:
		case DO_FIRE_DEATH:
		case DO_WET_DIE1:
		case DO_WET_DIE2:
		case DO_AIR_DEATH_START:
		case DO_AIR_DEATH_FALLING:
		case DO_AIR_DEATH_FINISH:
			return(true);
	}
	return(false);
}


/// <summary>
/// Is the infantry unable to move at the moment?
/// A soldier struggling back to its feet after being knocked prone is pinned in place
/// until it has finished doing so.
/// </summary>
/// <returns>bool; Is the infantry immobilized?</returns>
bool InfantryClass::Is_Immobilized(void) const
{
	return(ProneStruggleTimer > 0 || BASECLASS::Is_Immobilized());
}


/***********************************************************************************************
 * InfantryClass::Enter_Idle_Mode -- The infantry unit enters idle mode by this routine.       *
 *                                                                                             *
 *    Use this routine when the infantry unit as accomplished its task and needs to find       *
 *    something to do. The default behavior is to enter some idle state such as guarding.      *
 *                                                                                             *
 * INPUT:   initial  -- Is this called when the unit just leaves a factory or is initially     *
 *                      or is initially placed on the map?                                     *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/01/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool InfantryClass::Enter_Idle_Mode(bool initial, bool resume_waypoint)
{
	bool result = BASECLASS::Enter_Idle_Mode(initial, resume_waypoint);

	// An attack-move order keeps the mission it gave the soldier (InfantryClass::EnterIdleMode, 0x51CBA0).
	if (Has_Mega_Mission()) {
		return(result);
	}

	// A planned leg that the base routine has just issued is the unit's next mission, so the idle mission below must not replace it.
	if (Planned_Leg_Replaces_Idle(result)) {
		return(result);
	}

	MissionType order = MISSION_GUARD;

	if (TarCom != NULL) {
		order = MISSION_ATTACK;
		if (Mission == MISSION_SABOTAGE) {
			order = MISSION_SABOTAGE;
		}
		if (Mission == MISSION_CAPTURE) {
			order = MISSION_CAPTURE;
		}
	} else {

		Handle_Navigation_List();

		if (NavCom != NULL) {
			order = MISSION_MOVE;
			if (Mission == MISSION_CAPTURE) {
				order = MISSION_CAPTURE;
			}
			if (Mission == MISSION_SABOTAGE) {
				order = MISSION_SABOTAGE;
			}
		} else {

			if (Mission == MISSION_GUARD || Mission == MISSION_GUARD_AREA || Mission != MISSION_NONE && (Current_Mission_Control().IsZombie || Current_Mission_Control().IsParalyzed)) {
				return(false);
			}

			if (House->Is_Human_Player() || Team != NULL) {
				if (CurrentMission == MISSION_GUARD_AREA || ((Has_Ability(ABILITY_GUARD_AREA) || Class->IsDefaultToGuardArea) && Team == NULL)) {
					order = MISSION_GUARD_AREA;
				} else {
					order = MISSION_GUARD;
				}

			} else {
				if (House->IQ < Rule->IQGuardArea && CurrentMission != MISSION_GUARD_AREA) {
					order = MISSION_GUARD;
				} else if (SlaveOwner != NULL) {
					// A slave of a computer player stays put and waits for its miner's orders (InfantryClass::EnterIdleMode).
					order = MISSION_GUARD;
				} else {
					if (Is_Weapon_Equipped()) {
						order = MISSION_GUARD_AREA;
					} else {
						if (Class->IsEngineer || Class->IsVehicleThief) {
							order = MISSION_GUARD_AREA;
						} else {
							order = MISSION_GUARD;
						}
					}
				}
			}
		}
	}
	if (CurrentMission != MISSION_PATROL && CurrentMission != MISSION_GUARD_AREA && order != MISSION_NONE) {
		Assign_Mission(order);
	}
	return(result);
}


/***********************************************************************************************
 * InfantryClass::Random_Animate -- Randomly animate the infantry (maybe)                      *
 *                                                                                             *
 *    This routine is the random animator initiator for infantry units. This routine should    *
 *    be called regularly. On occasion, it will cause the infantry to go into an idle          *
 *    animation.                                                                               *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/01/1994 JLB : Created.                                                                 *
 *   12/13/1994 JLB : Does random facing change.                                               *
 *   07/02/1995 JLB : Nikoomba special effects.                                                *
 *=============================================================================================*/
bool InfantryClass::Random_Animate(void)
{
	if (Is_Ready_To_Random_Animate()) {
		IdleTimer = (int)Random_Double(Rule->RandomAnimateTime * (TICKS_PER_MINUTE/2), Rule->RandomAnimateTime * (TICKS_PER_MINUTE*2));

		/*
		**	Scared infantry will always follow the golden rule of civilians;
		**		"When in darkness or in doubt, run in circles, scream, and shout!"
		*/
		if (Class->IsFraidyCat && !House->Is_Human_Player() && Fear > FEAR_ANXIOUS) {
			Scatter(COORD_NONE, true);
			return(true);
		}

		int idle = Random_Pick(0, 10);
		// gamemd's UpdateIdleAction (0x51CDB0) draws again for a COW, and a low roll there makes the idle the wander case.
		if (Class->IsCow && Random_Pick(0, 10) < 5) {
			idle = 8;
		}
		switch (idle) {
			case 0:
				break;

			case 3:
			case 4:
			case 5:
				Do_Action(DO_IDLE1);
				break;

			case 6:
				PrimaryFacing.Set(Facing_Dir(Random_Pick(FACING_N, FACING_NW)));
				break;

			// The second idle animation keeps the facing, as in gamemd (InfantryClass::UpdateIdleAction, 0x51CDB0).
			case 1:
			case 2:
			case 7:
				Do_Action(DO_IDLE2);
				if (!IsSelected && IsOwnedByPlayer && Class->VoiceComment.Count() > 0 && Sim_Random_Pick(0, 2) == 0) {
					Unit_Voice_Effect((VocType)Class->VoiceComment[0], PositionCoord);
				}
				break;

			/*
			**	On occasion, civilian types will wander about.
			*/
			case 8:
				PrimaryFacing.Set(Facing_Dir(Random_Pick(FACING_N, FACING_NW)));
				// A COW scatters even under human control, as gamemd's case 8 does.
				if (Class->IsCow || (!House->Is_Human_Player() && Class->IsFraidyCat)) {
					Scatter(COORD_NONE, true);
				}
				break;

			case 9:
			case 10:
				PrimaryFacing.Set(Facing_Dir(Random_Pick(FACING_N, FACING_NW)));
				break;

		}
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * InfantryClass::Scatter -- Causes the infantry to scatter to nearby cell.                    *
 *                                                                                             *
 *    This routine is used when the infantry should scatter to a nearby cell. Scattering       *
 *    occurs as an occasional consequence of being fired upon. It is one of the features       *
 *    that makes infantry so "charming".                                                       *
 *                                                                                             *
 * INPUT:   threat   -- The coordinate source of the threat that is causing the infantry to    *
 *                      scatter. If the threat isn't from a particular direction, then this    *
 *                      parameter will be NULL.                                                *
 *                                                                                             *
 *          forced   -- The threat is real and a serious effort to scatter should be made.     *
 *                                                                                             *
 *          nokidding-- The scatter should affect the player's infantry even if it otherwise   *
 *                      wouldn't have.                                                         *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/24/1994 JLB : Created.                                                                 *
 *   12/12/1994 JLB : Flame thrower infantry always scatter.                                   *
 *   08/02/1996 JLB : Added the nokidding parameter                                            *
 *=============================================================================================*/
void InfantryClass::Scatter(Coord const & threat, bool forced, bool nokidding)
{
	/*
	**	A soldier that is digging in or dug in climbs out of it when the scatter is forced and
	**	insistent. A human player's soldier otherwise stays put (InfantryClass 0x51D0D0).
	*/
	bool const digging = Is_Digging_In();
	if (digging && forced && nokidding) {
		Do_Action(DO_UNDEPLOY);
	} else if (digging && House->Is_Human_Player()) {
		return;
	}

	/*
	**	A unit that is in the process of going somewhere will never scatter.
	*/
	if (Locomotion->Is_Moving()) forced = false;

	/*
	**	Certain missions prevent scattering regardless of whether it would be
	**	a good idea or not.
	*/
	if (!Current_Mission_Control().IsScatter && !forced) return;

	/*
	**	If the infantry is currently engaged in legitimate combat, then don't
	**	scatter unless forced to.
	*/
	if (!Class->IsFraidyCat && TarCom != NULL && !forced) return;

	/*
	**	Don't scatter if performing an action that can't be interrupted. Packing up is the one
	**	such action that does not stop it.
	*/
	if (Doing != DO_NOTHING && Doing != DO_UNDEPLOY && !MasterDoControls[Doing].Interrupt) return;

	/*
	**	For human players, don't scatter the infantry, if the special
	**	flag has not been enabled that allows infantry scatter.
	*/
	if (!Rule->IsScatter && !Has_Ability(ABILITY_SCATTER) && !nokidding && House->Is_Human_Player() && !forced && Team == NULL) return;

	if (forced || Class->IsFraidyCat) {
		FacingType	toface;

		if (threat != COORD_NONE) {
			toface = Dir_Facing(::Direction(threat, PositionCoord));
			toface = (FacingType)(toface + Random_Pick(FACING_FIRST, FACING_180) - FACING_90);
		} else {
			Point2D coord(Center_Coord().X, Center_Coord().Y);
			coord = Point2D(coord.X & (CELL_LEPTON_W-1), coord.Y & (CELL_LEPTON_H-1));

			if (coord != Point2D(CELL_LEPTON_W / 2, CELL_LEPTON_H / 2)) {
				toface = DirType(Gamemd_Atan2((double)(CELL_LEPTON_H / 2 - coord.Y), (double)(coord.X - CELL_LEPTON_W / 2))).As_Dir8();
			} else {
				toface = PrimaryFacing.Current().As_Dir8();
			}
			toface = (FacingType)(toface + FacingType(Random_Pick(FACING_FIRST, FACING_180) - FACING_90));
			Cell nearbyloc = Map.Nearby_Location(Destination_Coord().As_Cell(), Class->Speed, -1, MZONE_NORMAL, IsOnBridge, Point2D(1, 1), false, true);

			if (nearbyloc != CELL_NONE) {
				Assign_Destination(&Map[nearbyloc]);
				Step_Locomotor_At_Once();
				return;
			}
		}

		Cell altcell(0, 0);
		Cell newcell(0, 0);
		Cell _cell(Destination_Coord());

		CellClass *cellptr = &Map[_cell];

		int z = cellptr->Height + (Is_Moving_Onto_Bridge() ? BRIDGE_CELL_HEIGHT : 0);
		Coord destcoord = Destination_Coord();
		destcoord.Z = z * LEVEL_LEPTON_H;

		FacingType face;
		for (face = FACING_N; face < FACING_COUNT; face++) {
			FacingType newface = Facing_Add(toface, face);
			Cell checkcell = Adjacent_Cell(_cell, newface);
			CellClass *cptr = &Map[checkcell];

			if (Map.In_Local_Radar(checkcell) && Can_Enter_Cell(cptr, newface, Get_Cell_Height()) == MOVE_OK) {
				if (altcell == CELL_NONE) altcell = checkcell;
				if (CELL_NONE == Cell(0,0)) {
					Coord checkcoord = checkcell.As_Coord();
					checkcoord.Z = destcoord.Z;
					if (checkcell == TacticalMap->Coord_To_Cell(checkcoord) && !Map[checkcell].IsUnderBridge) {
						newcell = checkcell;
						break;
					}
				}
			}
		}

		Cell destination = newcell;
		if (destination == CELL_NONE) {
			destination = altcell;
		}

		if (destination != CELL_NONE) {
			Assign_Mission(MISSION_MOVE);
			Assign_Destination(&Map[destination]);
		}
	}
}


bool InfantryClass::Can_Infiltrate(BuildingClass const * building) const
{
	return(Class->IsAgent ? building->Class->IsSpyable : building->Class->IsCaptureable);
}


/// <summary>
/// Tells whether this Deployer=yes soldier is digging in or dug in, as
/// InfantryClass::IsDeployed (0x5228D0) does. A soldier packing up again counts as not deployed.
/// </summary>
bool InfantryClass::Is_Deployed(void) const
{
	if (!Class->IsDeployer) {
		return(false);
	}
	return(Is_Digging_In());
}


bool InfantryClass::Is_Digging_In(void) const
{
	return(Doing == DO_DEPLOY || Doing == DO_DEPLOYED || Doing == DO_DEPLOYED_FIRE || Doing == DO_DEPLOYED_IDLE);
}


/// <summary>
/// Digs in a Deployer=yes soldier, or packs up one that is dug in, as
/// InfantryClass::Mission_Unload (0x51F6E0) does. The soldier then guards where it stands.
/// </summary>
/// <returns>The delay in game frames before the guard mission runs again.</returns>
int InfantryClass::Do_MISSION_UNLOAD(void)
{
	if (!Class->IsDeployer) {
		return(BASECLASS::Do_MISSION_UNLOAD());
	}

	int delay = -1;
	if (Is_Deployed()) {
		if (Class->UndeployDelay < 0) {
			Do_Action(DO_UNDEPLOY, true);
		}
	} else {
		Do_Action(DO_DEPLOY, true);

		// An AreaFire deploy weapon aims at the soldier's own cell. The Desolator instead waits for the end of its deploy
		// animation before it guards and looks for a target (InfantryClass::Mission_Unload, 0x51F76D).
		WeaponTypeClass const * weapon = Get_Class_Weapon_Data(Class->DeployFireWeapon)->Weapon;
		if (weapon != NULL && weapon->IsAreaFire) {
			if (Class->IsDesolator) {
				delay = Class->DoControls[DO_DEPLOY].Count + 1;
			} else {
				Assign_Target(&Map[Get_Cell()]);
			}
		}
		if (Class->UndeployDelay >= 0) {
			delay = Class->UndeployDelay;
		}
	}
	Assign_Destination(NULL);

	// The guard mission takes over at once, so the order is carried out only once.
	Assign_Mission(MISSION_GUARD);
	Commence();

	// A soldier without an UndeployDelay of its own guards again after one frame.
	return(delay >= 0 ? delay : 1);
}


/// <summary>
/// Keeps a human player's dug-in soldier in place, and has a computer player's soldier pack up
/// before it sets off, as InfantryClass::Mission_Move (0x51F660) does.
/// </summary>
int InfantryClass::Do_MISSION_MOVE(void)
{
	if (Is_Deployed()) {
		if (House->Is_Human_Player()) {
			return(1);
		}
		if (Class->UndeployDelay < 0 && Do_Action(DO_UNDEPLOY)) {
			return(Class->DoControls[DO_UNDEPLOY].Count);
		}
	}
	return(BASECLASS::Do_MISSION_MOVE());
}


/// <summary>
/// Does a disguised soldier, such as a spy, look like a soldier of the given house (InfantryClass::IsDisguisedAs,
/// 0x5227F0)? The soldier's owner and its allies see it as it is, and so does a house with a detector in its cell.
/// Other houses are fooled only when the copied house is that house or one of its allies.
/// </summary>
bool InfantryClass::Is_Disguised_As(HouseClass const * house) const
{
	if (DisguiseType == NULL || house == NULL || House->Is_Ally(house) || Map[Get_Cell()].DisguiseSensorCount[house] > 0) {
		return(false);
	}
	return(DisguiseHouse == NULL || DisguiseHouse == house || house->Is_Ally(DisguiseHouse));
}


bool InfantryClass::Is_Amphibian_On_Land(void) const
{
	LandType const land = Map[Get_Cell()].Land_Type();
	return((land != LAND_WATER && land != LAND_BEACH) || IsOnBridge);
}


/// <summary>
/// Tells whether this soldier is idle enough to cheer, as InfantryClass::CanCheer (0x522BC0) does:
/// it must be on guard or area guard and standing ready, idling or already cheering.
/// </summary>
bool InfantryClass::Can_Cheer(void) const
{
	MissionType const mission = Get_Mission();
	if (mission != MISSION_GUARD && mission != MISSION_GUARD_AREA) {
		return(false);
	}
	return(Doing == DO_STAND_READY || Doing == DO_IDLE1 || Doing == DO_IDLE2 || Doing == DO_CHEER);
}


/// <summary>
/// Plays the Cheer sequence once, as InfantryClass::Cheer (0x522C00) does. The soldier then goes back
/// to standing ready by the usual end of a sequence. A type with no Cheer sequence does nothing.
/// </summary>
/// <param name="force">Skip Can_Cheer. A cheer that cannot interrupt the current sequence is dropped, not queued.</param>
void InfantryClass::Cheer(bool force)
{
	if (!force && !Can_Cheer()) {
		return;
	}
	Do_Action(DO_CHEER, false);
}


/***********************************************************************************************
 * InfantryClass::Do_Action -- Launches the infantry into an animation sequence.               *
 *                                                                                             *
 *    This starts the infantry into a choreographed animation sequence. These sequences can    *
 *    be as simple as standing up or lying down, but can also be complex, such as dying or     *
 *    performing some idle animation.                                                          *
 *                                                                                             *
 * INPUT:   todo     -- The choreographed sequence to start.                                   *
 *                                                                                             *
 *          force    -- Force starting this animation even if the current animation is flagged *
 *                      as uninterruptible. This is necessary for death animations.            *
 *                                                                                             *
 * OUTPUT:  bool; Was the animation started?                                                   *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/24/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool InfantryClass::Do_Action(DoType todo, bool force, bool randomize)
{
	// A dug-in soldier stands, fires and idles with its deployed sequences, and never lies down.
	// Walking ends the deployment without the Undeploy sequence.
	if (Is_Deployed()) {
		switch (todo) {
			case DO_STAND_READY:
			case DO_STAND_GUARD:
			case DO_PRONE:
			case DO_LIE_DOWN:
			case DO_GET_UP:
				todo = DO_DEPLOYED;
				break;

			case DO_FIRE_WEAPON:
			case DO_FIRE_PRONE:
			case DO_SECONDARY_FIRE:
			case DO_SECONDARY_PRONE:
				todo = DO_DEPLOYED_FIRE;
				break;

			case DO_IDLE1:
			case DO_IDLE2:
				todo = DO_DEPLOYED_IDLE;
				break;

			default:
				break;
		}
	}

	// A slave carrying a full load walks with its Carry sequence. gamemd checks this before the water
	// sequences, so the load keeps Carry in water (InfantryClass::PlayAnim, 0x51D6F0).
	if (todo == DO_WALK && SlaveOwner != NULL && Class->Capacity > 0 && Storage.Get_Total_Amount() >= Class->Capacity && Class->DoControls[DO_CARRY].Count > 0) {
		todo = DO_CARRY;
	}

	// An AmphibiousDestroyer soldier off a bridge on water or beach swims, treads water and fights with its wet
	// sequences, and plays EnterWaterSound or LeaveWaterSound as it changes between land and water.
	if (Class->MZone == MZONE_AMPHIBIOUS_DESTROYER && todo != DO_NOTHING) {
		int const on_land = Is_Amphibian_On_Land() ? 1 : 0;
		if (on_land == 0 && !Is_Only_Using_Land_Sequences(*Class)) {
			DoType const dry = todo;
			switch (todo) {
				case DO_WALK:
				case DO_CRAWL:
					todo = DO_SWIM;
					break;

				case DO_PRONE:
				case DO_STAND_READY:
					todo = DO_TREAD;
					break;

				case DO_IDLE1:
					todo = DO_WET_IDLE1;
					break;

				case DO_IDLE2:
					todo = DO_WET_IDLE2;
					break;

				case DO_GUN_DEATH:
					todo = DO_WET_DIE1;
					break;

				case DO_EXPLOSION_DEATH:
					todo = DO_WET_DIE2;
					break;

				// Only FireUp and FireProne have wet forms in gamemd (InfantryClass::PlayAnim, 0x51D6F0).
				// The secondary sequences play dry in water, unless Phobos rules or their keys say otherwise.
				case DO_FIRE_WEAPON:
				case DO_FIRE_PRONE:
					todo = DO_WET_ATTACK;
					break;

				case DO_SECONDARY_FIRE:
				case DO_SECONDARY_PRONE:
					if (Is_Secondary_Fire_For_Land(*Class)) {
						todo = DO_WET_ATTACK;
					}
					break;

				default:
					break;
			}
			if (Class->DoControls[todo].Count == 0) {
				todo = dry;
			}
		}
		if (LandState == 0 && on_land == 1) {
			DebugString("Water: %s leaves the water at %d,%d\n", Class->Name(), Get_Cell().X, Get_Cell().Y);
			Sound_Effect(Class->LeaveWaterSound, Center_Coord());
		} else if (LandState == 1 && on_land == 0) {
			DebugString("Water: %s enters the water at %d,%d\n", Class->Name(), Get_Cell().X, Get_Cell().Y);
			Sound_Effect(Class->EnterWaterSound, Center_Coord());
		}
		LandState = on_land;
	}

	// A type with Crawls=no never lies down, so it keeps running when it is shot at.
	if (todo == DO_LIE_DOWN && !Class->IsCrawling) {
		return(false);
	}

	// A soldier still falling on its parachute keeps its paradrop pose.
	if (Doing == DO_PARADROP && IsFalling) {
		return(false);
	}

	// As InfantryClass::PlayAnim (0x51D6F0): a soldier standing in the air hovers when its art has a
	// Hover sequence, and a soldier at panic fear runs with its Panic sequence.
	if (todo == DO_STAND_READY && In_Air() && !IsOnBridge && Class->DoControls[DO_HOVER].Frame > 0) {
		todo = DO_HOVER;
	} else if (todo == DO_WALK && Fear >= FEAR_PANIC && Class->DoControls[DO_PANIC].Count > 0) {
		todo = DO_PANIC;
	}

	if (todo == DO_NOTHING || Class->DoControls[todo].Count == 0) {
		return(false);
	}

	if (todo != Doing && (Doing == DO_NOTHING || force || MasterDoControls[Doing].Interrupt)) {
		Doing = todo;

		// gamemd scales only these sequences' rates by the game speed (InfantryClass::PlayAnim, 0x51D6F0).
		bool const follows_speed = todo == DO_IDLE1 || todo == DO_IDLE2 || todo == DO_WET_IDLE1 || todo == DO_WET_IDLE2 || todo == DO_HOVER || todo == DO_CHEER;
		Set_Rate(Sequence_Rate(*Class, todo, MasterDoControls[todo].Rate, follows_speed));
		if (randomize) {
			Set_Stage(Random_Pick(0,std::max((int)Class->DoControls[todo].Count, 1) - 1));
		} else {
			Set_Stage(0);
		}

		/*
		**	Kludge to make sure that if infantry is in the dying animation, it isn't still
		**	moving as well.
		*/
		if (Strength == 0) {
			Stop_Driver();
		}

		/*
		**	Since the animation sequence might be interrupted. Set any flags
		**	necessary so that if interrupted, the affect on the infantry is
		**	still accomplished.
		*/
		switch (todo) {
			case DO_LIE_DOWN:
				IsProne = true;
				break;

			case DO_GET_UP:
				IsProne = false;
				break;

			case DO_DEPLOY:
				IsProne = false;
				AutoTest_Note_Stance_Change(House);
				Sound_Effect(Class->DeploySound, PositionCoord);
				break;

			case DO_UNDEPLOY:
				AutoTest_Note_Stance_Change(House);
				Sound_Effect(Class->UndeploySound, PositionCoord);
				break;

			default:
				break;
		}

		return(true);
	}

	return(false);
}


/// <summary>
/// Ends the fall of a soldier that crashed in the air (UnitClass and InfantryClass notice 0x117C,
/// 0x522A60). The soldier plays its last air death sequence where it landed and is removed when the
/// sequence ends. Nothing under it is crushed.
/// </summary>
void InfantryClass::Land_Crashed(void)
{
	DebugString("Crash: %s lands at %d,%d\n", Class->Name(), Get_Cell().X, Get_Cell().Y);
	Do_Action(DO_AIR_DEATH_FINISH, true);
}


/***********************************************************************************************
 * InfantryClass::Stop_Driver -- Stops the infantry from moving any further.                   *
 *                                                                                             *
 *    This is used to stop the infantry from animating in movement. This function will stop    *
 *    the infantry moving and revert it to either a prone or standing.                         *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Was the driving stopped?                                                     *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/24/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool InfantryClass::Stop_Driver(void)
{
	if (IsProne) {
		Do_Action(DO_PRONE);
	} else {
		Do_Action(DO_STAND_READY);
	}

	if (Can_Enter_Cell(&Map[(Coord const &)PositionCoord], PrimaryFacing.Current().As_Dir8(), Get_Cell_Height()) == MOVE_OK) {
		IsZoneCheat = false;
	} else {
		IsZoneCheat = true;
	}

	return(BASECLASS::Stop_Driver());
}


/***********************************************************************************************
 * InfantryClass::Start_Driver -- Handles giving immediate destination and move orders.        *
 *                                                                                             *
 *    Use this routine to being the infantry moving toward the destination specified. The      *
 *    destination is first checked to see if there is a free spot available. Then the infantry *
 *    reserves that spot and begins movement toward it.                                        *
 *                                                                                             *
 * INPUT:   headto   -- The coordinate location desired for the infantry to head to.           *
 *                                                                                             *
 * OUTPUT:  bool; Was the infantry successfully started on its journey? Failure may be because *
 *                the specified destination could not contain the infantry unit.               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/21/1994 JLB : Created.                                                                 *
 *   05/14/1995 JLB : Tries to move to closest spot possible.                                  *
 *   05/15/1995 JLB : Uses closest spot if moving onto transport.                              *
 *=============================================================================================*/
bool InfantryClass::Start_Driver(Coord & headto)
{
	Coord old = headto;

	/*
	**	Convert the head to coordinate to a legal sub-position location.
	*/
	headto = Map[headto].Closest_Free_Spot(Move_Coord(headto, DirType().Direction(Center_Coord(), headto)+((DIR_S << 8)-1), CELL_LEPTON / 2 - 4), false, Map[headto].IsUnderBridge);
	if (headto == COORD_NONE && Can_Enter_Cell(&Map[old]) == MOVE_OK) {
		headto = Map[old].Closest_Free_Spot(Move_Coord(old, DirType().Direction(Center_Coord(), headto)+((DIR_S << 8)-1), CELL_LEPTON / 2), true, Map[old].IsUnderBridge);
	}

	/*
	**	If the infantry started moving, then fixup the occupation bits.
	*/
	if (headto != COORD_NONE && BASECLASS::Start_Driver(headto)) {
		if (!IsActive) return(false);

		/*
		**	Remove the occupation bit from the infantry's current location.
		*/
		Clear_Occupy_Bit(PositionCoord);

		/*
		**	Set the occupation bit for the new headto location.
		*/
		Set_Occupy_Bit(headto);
		return(true);
	}

	return(false);
}


/***********************************************************************************************
 * InfantryClass::Limbo -- Performs cleanup operations needed when limboing.                   *
 *                                                                                             *
 *    This routine will clean up the infantry occupation bits (as necessary) as well as stop   *
 *    the infantry movement process when it gets limboed.                                      *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Was the infantry unit limboed?                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/22/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool InfantryClass::Limbo(void)
{
	LandState = 2;
	Locomotion->Stop_Movement_Animation();
	return(BASECLASS::Limbo());
}


/***********************************************************************************************
 * InfantryClass::Fire_At -- Fires projectile from infantry unit.                              *
 *                                                                                             *
 *    Use this routine when the infantry unit wishes to fire a projectile. This routine        *
 *    will launch the projectile and perform any other necessary infantry specific operations. *
 *                                                                                             *
 * INPUT:   target   -- The target of the attack.                                              *
 *                                                                                             *
 *          which    -- Which weapon to use for firing. 0=primary, 1=secondary.                *
 *                                                                                             *
 * OUTPUT:  Returns with pointer to the projectile launched. If none could be launched, then   *
 *          NULL is returned. If there is already the maximum bullet objects in play, then     *
 *          this could happen.                                                                 *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/26/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
BulletClass * InfantryClass::Fire_At(AbstractClass * target, int which)
{
	IsFiring = false;

	BulletClass * bullet = BASECLASS::Fire_At(target, which);
	if (bullet != NULL && TClass->MaxAmmo > 0 && Ammo < TClass->MaxAmmo && (!TClass->IsManualReload || (Transporter != NULL && Reloads_In_Transport(*TClass))) && Rounds_Per_Shot(Get_Class_Weapon_Data(which)->Weapon) != 0) {
		Start_Reloading();
	}
	if (bullet != NULL && !IsInLimbo) {

		/*
		**	For fraidycat infantry that run out of ammo, always go into
		**	a maximum fear state at that time.
		*/
		if (Class->IsFraidyCat && !Ammo) {
			Fear = FEAR_MAXIMUM;
			if (Mission == MISSION_ATTACK || Mission == MISSION_HUNT) {
				Assign_Mission(MISSION_GUARD);
			}
		}
	}
	return(bullet);
}


/***********************************************************************************************
 * InfantryClass::Unlimbo -- Unlimbo infantry unit in legal sub-location.                      *
 *                                                                                             *
 *    This will attempt to unlimbo the infantry unit at the designated coordinate, but will    *
 *    ensure that the coordinate is a legal subposition.                                       *
 *                                                                                             *
 * INPUT:   coord    -- The coordinate to unlimbo the infantry at.                             *
 *                                                                                             *
 *          facing   -- The desired initial facing for the infantry unit.                      *
 *                                                                                             *
 *          strength -- The desired initial strength for the infantry unit.                    *
 *                                                                                             *
 *          mission  -- The desired initial mission for the infantry unit.                     *
 *                                                                                             *
 * OUTPUT:  bool; Was the infantry unlimboed successfully?                                     *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/26/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool InfantryClass::Unlimbo(Coord const & xcoord, Dir256 facing)
{
	LandState = 2;
	int height = Map.Get_Height_GL(xcoord);
	Coord coord = xcoord;

	if (coord.Z == height) {

		/*
		**	Make sure that the infantry start in a legal position on the map.
		*/
		coord = Map[xcoord].Closest_Free_Spot(xcoord, ScenarioInit || !Map.In_Local_Radar(xcoord.As_Cell()));
		if (coord == COORD_NONE) {
			return(false);
		}
		coord.Z = height;
	}

	if (BASECLASS::Unlimbo(coord, facing)) {

		/*
		**	If there is no sight range, then this object isn't discovered by the player unless
		**	it actually appears in a cell mapped by the player.
		*/
		if (Class->SightRange == 0) {
			Forget_Human_Discovery();
		}

		if (coord.Z <= height + BRIDGE_LEPTON_HEIGHT) {
			Set_Occupy_Bit(coord);
		}

		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * InfantryClass::Greatest_Threat -- Determines greatest threat (target) for infantry unit.    *
 *                                                                                             *
 *    This routine intercepts the Greatest_Threat request and adds the appropriate target      *
 *    types to search for. For regular infantry, this consists of all the ground types. For    *
 *    rocket launching infantry, this also includes aircraft.                                  *
 *                                                                                             *
 * INPUT:   threat   -- The basic threat control value.                                        *
 *                                                                                             *
 * OUTPUT:  Returns with the best target for this infantry unit to attack. If no suitable      *
 *          target could be found, then TARGET_NONE is returned.                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/01/1995 JLB : Created.                                                                 *
 *   09/28/1995 JLB : Engineers try to recapture buildings first.                              *
 *=============================================================================================*/
AbstractClass * InfantryClass::Greatest_Threat(ThreatType threat, Coord const & coord, bool onlyenemy) const
{
	PerfScope threat_scope(PERF_FRAME_THREAT);
	/*
	**	A computer's engineer (Engineer=yes, whether or not it carries a weapon) considers only buildings that can
	**	be captured as being a threat. If there is a building that needs to be recaptured and it is nearby
	**	then automatically head toward it to recapture it. A spy or any other Infiltrate=yes soldier gets
	**	no such treatment (InfantryClass::GreatestThreat, 0x51E140).
	*/
	if (!House->Is_Human_Player() && Class->IsEngineer) {
		if (House->ToCapture != NULL && Distance_To(House->ToCapture) < 15 * CELL_LEPTON) {
			return(House->ToCapture);
		}
		threat = ThreatType(threat | THREAT_CAPTURE);
	}

	if (Class->IsVehicleThief) {
		if (NavCom != NULL && NavCom->Is_Techno() && ((TechnoClass *)NavCom)->Considered_Vehicle() && !((TechnoClass *)NavCom)->TClass->IsTrain && ((TechnoClass *)NavCom)->TClass->IsVehicleThiefAllowed && !Is_Theft_Refused((TechnoClass *)NavCom) && Distance(NavCom) < 15 * CELL_LEPTON) {
			return(NavCom);
		}
	}

	if (!Is_Weapon_Equipped()) {
		if (!Class->IsCapture && !Class->IsVehicleThief) {
			return(NULL);
		}
		if (Class->IsVehicleThief) {
			threat = ThreatType((threat & ~(THREAT_BUILDINGS|THREAT_VEHICLES|THREAT_BOATS|THREAT_AIR)) | THREAT_VEHICLES);
		}
	}

	if ((threat & (THREAT_INFANTRY|THREAT_VEHICLES|THREAT_BUILDINGS|THREAT_TIBERIUM|THREAT_CIVILIANS|THREAT_POWER|THREAT_FACTORIES|THREAT_BASE_DEFENSE|THREAT_OCCUPIABLE|THREAT_TECH)) == 0) {
		threat = ThreatType(threat | Weapon_Threats());
	}

	/*
	**	Organic weapon types don't consider anything but infantry to be a threat. Such
	**	weapon types would be the dog jaw and the medic first aid kit.
	*/
	if (Is_Weapon_Equipped() && PrimaryWeapon->WarheadPtr->IsOrganic) {
		threat = ThreatType(threat & ~(THREAT_BUILDINGS|THREAT_VEHICLES|THREAT_BOATS|THREAT_AIR));
	}

	/*
	**	If this is a bomber type, then allow buildings to be considered a threat.
	*/
	if ((Class->IsBomber || Has_Ability(ABILITY_C4)) && !House->Is_Human_Player()) {
		threat = ThreatType(threat | THREAT_BUILDINGS);
	}

	/*
	**	Special hack: if it's a thief, then the only possible objects to
	**	consider are tiberium-processing objects (silos & refineries).
	*/
	if (Class->IsThief) {
		threat = ThreatType(threat | THREAT_CAPTURE | THREAT_TIBERIUM);
	}
	return(BASECLASS::Greatest_Threat(threat, coord, onlyenemy));
}


// A click on a structure that this soldier can garrison is a Capture order (InfantryClass::MouseOverObject,
// 0x51E3B0). A held force-attack key stops that order unless the caller disallows force, so the click takes
// the other actions instead.
static bool Is_Garrison_Click(InfantryClass const * infantry, ObjectClass const * object, bool disallow_force)
{
	if (object->RTTI != RTTI_BUILDING || !infantry->House->Is_Player_Control()) {
		return(false);
	}
	bool const forcefire = !disallow_force && (Keyboard->Down(Options.KeyForceAttack1) || Keyboard->Down(Options.KeyForceAttack2));
	return(!forcefire && ((BuildingClass const *)object)->Can_Be_Occupied_By(infantry));
}


/***********************************************************************************************
 * InfantryClass::What_Action -- Infantry units might be able to capture -- check.             *
 *                                                                                             *
 *    This routine checks to see if the infantry unit can capture the specified object rather  *
 *    than merely attacking it. If this is the case, then ACTION_CAPTURE will be returned.     *
 *                                                                                             *
 * INPUT:   object   -- The object that the mouse is currently over.                           *
 *                                                                                             *
 * OUTPUT:  Returns the action that will be performed if the mouse were clicked over the       *
 *          object specified.                                                                  *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/01/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
ActionType InfantryClass::What_Action(ObjectClass const * object, bool disallow_force) const
{
	assert(object != NULL);

	ActionType action = BASECLASS::What_Action(object, disallow_force);

	// A Shift-click toggles the selection of any own object, a transport included (InfantryClass::MouseOverObject, 0x51E3B0).
	if (action == ACTION_TOGGLE_SELECT) {
		return(action);
	}

	// A player's engineer offers to disarm a bomb the player sees (InfantryClass::MouseOverObject, 0x51E3B0).
	if (Class->IsEngineer && House->Is_Player_Control() && object->Is_Techno() && ((TechnoClass const *)object)->Is_Bomb_Visible()) {
		return(ACTION_DISARM_BOMB);
	}

	/*
	**	If this is an engineer/renovator, we have to make some adjustments.
	**	If the cursor is over an enemy building, return action-none.  If it's
	**	over a friendly building, we have to return action-capture so he can
	**	renovate it.
	**	However, abort the whole thing if the building is a barrel or mine.
	*/
	// These rules come before the garrison, grinder and reactor rules, so an engineer repairs a damaged reactor or grinder
	// and does not enter it (InfantryClass::MouseOverObject, 0x51E3B0). A tunnel entrance of Ares still takes it in.
	if (Class->IsEngineer && object->RTTI == RTTI_BUILDING && House->Is_Player_Control() && !((BuildingClass const *)object)->Class->Is_Tunnel_Entrance()) {
		BuildingClass const * bldg = (BuildingClass *)object;
		if (!bldg->Considered_Vehicle() || bldg->Class->IsMobileWar) {
			if (bldg->Class->IsRepairable || bldg->Class->IsMobileWar) {
				if (bldg->Class->IsBridgeRepairHut) {
					return(Map.Can_Repair_Bridge(bldg->Center_Coord()) ? ACTION_GREPAIR : ACTION_NO_GREPAIR);
				}
				if (House->Is_Ally(bldg) || (Is_Passive_Occupiable_Building(bldg) && !bldg->IsBeingWarpedOut)) {
					// An engineer cannot restore a structure with EngineerRepairable=no (Ares).
					if (!bldg->Class->IsEngineerRepairable && !bldg->Class->IsMobileWar) {
						return(ACTION_SELECT);
					}
					// A wounded engineer offers to go into a hospital before the wrench is offered over it (InfantryClass::MouseOverObject, 0x51E3B0).
					if (bldg->Class->IsHospital && HealthRatio < Rule->ConditionGreen) {
						return(ACTION_ENTER);
					}
					if (bldg->HealthRatio == Rule->ConditionGreen) {
						if (bldg->Class->IsGrinding) {
							return(Offers_To_Grind(*bldg, *this) ? ACTION_ENTER : ACTION_NO_ENTER);
						}
						return(ACTION_NO_GREPAIR);
					}
					return(ACTION_GREPAIR);
				} else {

					if (bldg->Class->IsCaptureable) {
						// The Multi Engineer option of Yuri's Revenge has no pointer of its own.
						return(bldg->Engineer_Rule() == EngineerRules::RuleType::CAPTURE_LEVEL ? ACTION_DAMAGE : ACTION_CAPTURE);
					}
				}
			}
		}

	}

	if (Is_Garrison_Click(this, object, disallow_force)) {
		return(ACTION_CAPTURE);
	}

	if (object->RTTI == RTTI_BUILDING && House->Is_Player_Control() && ((BuildingClass const *)object)->Class->IsGrinding && House->Is_Ally(object)) {
		// Over an allied grinder gamemd shows the refused cursor (InfantryClass::MouseOverObject, 0x51E3B0). The enter and refuse answers
		// belong to allied structures only, so an enemy grinder stays an ordinary target and the attack order stands.
		return(Offers_To_Grind(*(BuildingClass const *)object, *this) ? ACTION_ENTER : ACTION_NO_ENTER);
	}

	if (object->RTTI == RTTI_BUILDING && House->Is_Player_Control() && ((BuildingClass const *)object)->Class->Absorbs_Infantry() && House->Is_Ally(object)) {
		return(((BuildingClass const *)object)->Can_Absorb(this) ? ACTION_ENTER : ACTION_NO_ENTER);
	}

	// An engineer's weapon only defuses bombs, so an engineer attacks nothing, not even with the force-fire key (InfantryClass::MouseOverObject, 0x51E3B0).
	if (Class->IsEngineer && action == ACTION_ATTACK) {
		return(ACTION_NOMOVE);
	}

	// Force-move outranks a healer's offer over a transport, and is the only way to board one.
	if (Combat_Damage() < 0 && House->Is_Player_Control() && (object != this || !Class->IsNoSelfGuardArea)) {
		if (House->Is_Ally(object)) {
			if (object == this) {
				return(ACTION_GUARD_AREA);
			}
			const TechnoClass *tech = ::Dynamic_Cast<TechnoClass const *>(object);
			bool const boarding = !disallow_force && Boards_Instead_Of_Healing(object);
			if (!boarding && Can_Heal(object) && object->HealthRatio < Rule->ConditionGreen) {
				return(object->RTTI == RTTI_INFANTRY ? ACTION_HEAL : ACTION_GREPAIR);
			}
			if (tech == NULL || !tech->TClass->Max_Passengers()) {
				if (action == ACTION_GUARD_AREA || action == ACTION_MOVE) {
					return(action);
				}
				return(ACTION_SELECT);
			}
		} else {
			//return(ACTION_NOMOVE);
			return(ACTION_ATTACK_SUPPORT);
		}
	}

	/*
	**	See if it's a thief attacking an enemy vehicle, let him CAPTURE it.
	*/
	if (House->Is_Player_Control() && Class->IsVehicleThief && object->RTTI != RTTI_BUILDING && object->Considered_Vehicle()) {
		if (object->TClass->IsTrain) {
			return(ACTION_SELECT);
		}
		if (((UnitClass *)object)->House != House) {
			if (!object->TClass->IsVehicleThiefAllowed || Is_Theft_Refused((TechnoClass const *)object)) {
				return(ACTION_SELECT);
			}
			if (Scen->Special.IsHarvesterImmune && Rule->HarvesterUnit.Is_In_List(((UnitClass *)object)->Class)) {
				return(ACTION_SELECT);
			}
			return(ACTION_CAPTURE);
		}
	}

	// A CanDrive soldier takes over a vehicle that its owner may be driven from (Ares).
	if (House->Is_Player_Control() && !Class->IsVehicleThief && Can_Drive(object)) {
		return(ACTION_CAPTURE);
	}

	if (object->RTTI == RTTI_BUILDING && House->Is_Ally(object) && House->Is_Player_Control()) {
		BuildingClass const * bldg = (BuildingClass *)object;
		if (bldg->Class->IsHospital) {
			if (Strength < Class->MaxStrength) {
				switch (((InfantryClass *)this)->Transmit_Message(RADIO_CAN_LOAD, (RadioClass *)object)) {
					case RADIO_ROGER:
						action = ACTION_ENTER;
						break;

					case RADIO_NEGATIVE:
						action = ACTION_NO_ENTER;
						break;
				}
			} else {
				action = ACTION_NO_ENTER;
			}
		}
	}

	if (object->RTTI == RTTI_BUILDING && House->Is_Ally(object) && House->Is_Player_Control()) {
		BuildingClass const * bldg = (BuildingClass *)object;
		if (bldg->Class->IsArmory) {
			if (!Veterancy.Is_Elite()) {
				switch (((InfantryClass *)this)->Transmit_Message(RADIO_CAN_LOAD, (RadioClass *)object)) {
					case RADIO_ROGER:
						action = ACTION_ENTER;
						break;

					case RADIO_NEGATIVE:
						action = ACTION_NO_ENTER;
						break;
				}
			} else {
				action = ACTION_NO_ENTER;
			}
		}
	}

	/*
	**	See if it's a commando, and if he's attacking a building,
	**	have him return ACTION_SABOTAGE instead. A structure that disallows C4, such as a
	**	barrel, gets the normal attack (InfantryClass::MouseOverObject, 0x51E3B0).
	*/
	if (House->Is_Player_Control() && (Class->IsBomber || Has_Ability(ABILITY_C4)) && action == ACTION_ATTACK && object->RTTI == RTTI_BUILDING && !((BuildingClass const *)object)->Class->Is_Single_Cell_Vehicle()) {
		BuildingClass const * obj = (BuildingClass *)object;
		return(obj->Class->Can_Plant_C4() ? ACTION_SABOTAGE : ACTION_ATTACK);
	}

	// A weapon with SabotageCursor=yes shows the demolition cursor over any target, except a vehicle inside a bunker, which gives the select cursor (InfantryClass::MouseOverObject, 0x51E3B0).
	if (action == ACTION_ATTACK) {
		WeaponTypeClass const * weapon = Weapon_Against((AbstractClass *)object);
		if (weapon != NULL && weapon->IsSabotageCursor) {
			if (object->RTTI == RTTI_UNIT && ((TechnoClass const *)object)->BunkerLinkedItem != NULL) {
				return(ACTION_SELECT);
			}
			return(ACTION_DEMOLISH);
		}
	}

	// Over a C4-capable structure, the selected weapon's MigAttackCursor gives the airstrike action (InfantryClass::MouseOverObject, 0x51E3B0).
	if (action == ACTION_ATTACK && object->RTTI == RTTI_BUILDING) {
		WeaponTypeClass const * weapon = Weapon_Against((AbstractClass *)object);
		if (weapon != NULL && weapon->IsMigAttackCursor && ((BuildingClass const *)object)->Class->Can_Plant_C4()) {
			action = ACTION_AIR_STRIKE;
		}
	}

	/*
	**	Only a soldier that can deploy does anything when clicked on itself.
	*/
	if (action == ACTION_SELF && !Class->IsDeployer) {
		action = ACTION_NONE;
	}

	// A soldier whose UndeployDelay is set packs up and digs in by its own timer, so clicking it does not deploy it (InfantryClass::MouseOverObject, 0x51E3B0).
	if (action == ACTION_SELF && House->Is_Player_Control() && Class->IsDeployer && Class->UndeployDelay >= 0 && (Is_Deployed() || Doing == DO_UNDEPLOY)) {
		return(ACTION_NO_DEPLOY);
	}

	if (House->Is_Player_Control() && Is_Deployed()) {
		if (action == ACTION_MOVE) {
			return(ACTION_NOMOVE);
		}
		// A dug-in soldier attacks only what its deploy weapon reaches with a clear line (InfantryClass::MouseOverObject, 0x51E3B0, IsCloseEnough).
		if (action == ACTION_ATTACK && (!Class->IsDeployFire || !Is_Close_Enough((AbstractClass *)object, Class->DeployFireWeapon))) {
			return(ACTION_NOMOVE);
		}
	}

	/*
	**	Check to see if it can enter a transporter.
	*/
	if (action != ACTION_NO_ENTER && action != ACTION_ATTACK) {
		action = Transport_Enter_Action(object, action);
	}

	if (House->Is_Player_Control() && Class->IsCapture) {
		if (action == ACTION_ATTACK) {
			if (!House->Is_Ally(object) && (
				(object->RTTI == RTTI_BUILDING && Can_Infiltrate((BuildingClass const *)object)) )
				) {

					// A single-cell deployed vehicle is not a C4 target (IsStrange in gamemd, 0x51E3B0).
					if (Class->IsBomber && ((BuildingClass const *)object)->Class->Is_Single_Cell_Vehicle()) {
						return(ACTION_ATTACK);
					}

					/*
					**	If we're trying to capture a building, make sure we can get
					**	to it.  Find an adjacent cell that's the same zone as us.
					**	The target circumstance is a naval yard that doesn't touch
					**	the shore - a total island.  In that case, we can't capture
					**	it, so we shouldn't show the action-capture cursor.
					*/
					action = ACTION_CAPTURE;
					if (object->RTTI == RTTI_BUILDING) {
						Cell cell = object->Center_Coord().As_Cell();
						int targzone = Map.Get_Cell_Zone(Get_Target_Cell(), Class->MZone, IsOnBridge);
						Cell const *list = ((BuildingClass *)object)->Class->Occupy_List(false);
						bool found = false;
						while (*list != REFRESH_EOL && !found) {
							Cell newcell = cell + *list++;
							for (FacingType i=FACING_N; i < FACING_COUNT; i++) {
								Cell adjcell = Adjacent_Cell(newcell, i);
								if (Map.Get_Cell_Zone(adjcell, Class->MZone, false) == targzone) {
									found = true;
									break;
								}
							}
						}
						if (!found) {
							action = ACTION_NONE;
						}
					}
			} else {
				if (!Is_Weapon_Equipped()) {
					//action = ACTION_NONE;
				}
			}
		}
	}

	if (action == ACTION_ATTACK) {
		if (!Is_Weapon_Equipped()) {
			action = ACTION_ATTACK_SUPPORT;
		}
	}

	// An Ivan's attack order bombs only a Bombable object that carries no bomb yet (InfantryClass::What_Action, 0x51E3B0).
	if (House->Is_Player_Control() && action == ACTION_ATTACK && Class->IsIvan) {
		bool const bombed = object->Is_Techno() && ((TechnoClass const *)object)->BombDetonateFrame != -1;
		action = (object->Class_Of() != NULL && object->Class_Of()->IsBombable && !bombed) ? ACTION_IVAN_BOMB : ACTION_NO_IVAN_BOMB;
	}

	/*
	**	If it doesn't know what to do with the object, then just
	**	say it can't move there.
	*/
	if (House->Is_Player_Control() && action == ACTION_NONE) action = ACTION_NOMOVE;

	return(Refuse_Immune_Target(*object, action));
}


/***********************************************************************************************
 * InfantryClass::Active_Click_With -- Handles action when clicking with infantry soldier.     *
 *                                                                                             *
 *    This routine is called when the player clicks over an object while this infantry soldier *
 *    is selected. Capture attempts are prohibited if the infantry cannot capture. The         *
 *    command might respond if told to sabotage something.                                     *
 *                                                                                             *
 * INPUT:   action   -- The action that is nominally to be performed.                          *
 *                                                                                             *
 *          object   -- The object over which the mouse was clicked.                           *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/08/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool InfantryClass::Active_Click_With(ActionType action, ObjectClass * object, bool is_waypoint)
{
	action = What_Action(object, is_waypoint);

	switch (action) {
		case ACTION_GREPAIR:
			action = Combat_Damage() < 0 ? ACTION_ATTACK : ACTION_CAPTURE;
			break;

		case ACTION_DAMAGE:
			action = ACTION_CAPTURE;
			break;

		case ACTION_HEAL:
		case ACTION_IVAN_BOMB:
		case ACTION_DISARM_BOMB:
		// An airstrike click is an ordinary attack mission (FootClass::ObjectClickedAction, 0x4D74E0).
		case ACTION_AIR_STRIKE:
		case ACTION_DEMOLISH:
			action = ACTION_ATTACK;
			break;

		case ACTION_NO_IVAN_BOMB:
			return(false);

		case ACTION_SABOTAGE:
		case ACTION_ATTACK:
		case ACTION_GUARD_AREA:
		case ACTION_MOVE:
			action = action;
			break;

		default:
			break;
	}

	return(BASECLASS::Active_Click_With(action, object, is_waypoint));
}


/***********************************************************************************************
 * InfantryClass::Full_Name -- Fetches the full name of the infantry unit.                     *
 *                                                                                             *
 *    This routine will return with the full name (as a text number) for this infantry         *
 *    unit. Typically, this is the normal name, but in cases of civilian type survivors from   *
 *    a building explosion, it might be a technician instead. In such a case, the special      *
 *    technician name number is returned instead.                                              *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the full name to use for this infantry unit.                          *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/30/1995 JLB : Created.                                                                 *
 *   10/28/1996 JLB : Spy returns "enemy soldier" text name.                                   *
 *=============================================================================================*/
const char * InfantryClass::Full_Name(void) const
{
	if (IsTechnician) {
		return(Fetch_String(TXT_TECHNICIAN));
	}

	if (Is_Disguised_To_Player()) {
		return(DisguiseType->Full_Name());
	}

	if (Class->IsDisguised && !House->Is_Player_Control() && Rule->Disguise != NULL) {
		return(Rule->Disguise->Full_Name());
	}

	return(Class->Full_Name());
}


/***********************************************************************************************
 * InfantryClass::Mission_Attack -- Intercept attack mission for special handling.             *
 *                                                                                             *
 *    This routine intercepts the normal attack mission and if an engineer is detected and the *
 *    target is a building, then the engineer will be automatically assigned the capture       *
 *    mission. In other cases, the normal attack logic will proceed.                           *
 *    The capture mission is forced at once (MissionClass::ForceMission 0x5B2FD0), as          *
 *    InfantryClass::Mission_Attack (0x51F3E0) does, not queued.                               *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the number of game frames to delay before calling this routine again. *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/07/1995 JLB : Created.                                                                 *
 *   04/15/1996 BWG : Engineers can only attack their own house's buildings now.               *
 *   05/29/1996 JLB : Engineers can now damage/capture enemy buildings.                        *
 *=============================================================================================*/
int InfantryClass::Do_MISSION_ATTACK(void)
{
	BuildingClass * building = dynamic_cast<BuildingClass *>(TarCom);
	bool const is_c4 = Class->IsBomber || Has_Ability(ABILITY_C4);
	if (is_c4 && building != NULL && building->Class->Can_Plant_C4()) {
		Assign_Destination(TarCom);
		Assign_Mission(MISSION_SABOTAGE);
		return(1);
	}

	// Only a computer's soldier turns an attack on a structure into a capture: an Infiltrate=yes soldier, or an Occupier=yes or
	// Assaulter=yes one that can garrison the structure. A player's soldier fires its weapon instead, and an unarmed one such as an
	// engineer does nothing (InfantryClass::Mission_Attack, 0x51F3E0).
	if (Try_Capture_Building_Target()) {
		return(1);
	}

	// A human player's dug-in soldier never walks to its target. It keeps the target while its deploy weapon reaches it, takes the greatest
	// threat in range when it does not, and goes back to idle with none (InfantryClass::Mission_Attack, 0x51F3E0, calling vt_entry_428, 0x51F330).
	if (House->Is_Human_Player() && Is_Deployed()) {
		Refresh_Deployed_Target();
		return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
	}

	return(BASECLASS::Do_MISSION_ATTACK());
}


/// <summary>
/// The hunt mission for a soldier. A computer's soldier that holds a structure as its target goes to it when it infiltrates or can
/// garrison it, and a dug-in one with no target packs up, as InfantryClass::Mission_Hunt (0x51F540) does. It switches to Capture at once
/// through MissionClass::ForceMission (0x5B2FD0). Anything else is FootClass::Mission_Hunt.
/// </summary>
/// <returns>The delay in game frames before the hunt mission runs again.</returns>
int InfantryClass::Do_MISSION_HUNT(void)
{
	if (Try_Capture_Building_Target()) {
		return(1);
	}

	if (!House->Is_Human_Player() && Is_Deployed() && TarCom == NULL) {
		Do_Action(DO_UNDEPLOY, false, false);
		return(1);
	}

	return(BASECLASS::Do_MISSION_HUNT());
}


bool InfantryClass::Try_Capture_Building_Target(void)
{
	if (!House->Is_Human_Player() && TarCom != NULL && TarCom->RTTI == RTTI_BUILDING) {
		if (Class->IsCapture) {
			Assign_Destination(TarCom);
			Force_Mission(MISSION_CAPTURE);
			return(true);
		}
		if ((Class->IsOccupier || Class->IsAssaulter) && ((BuildingClass const *)TarCom)->Can_Be_Occupied_By(this)) {
			Assign_Destination(TarCom);
			Force_Mission(MISSION_CAPTURE);
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Does a computer's soldier keep the allied target it holds? Only an engineer does, or a soldier that can garrison the
/// structure it targets (TechnoClass::Update, 0x6FA39D).
/// </summary>
bool InfantryClass::Keeps_Allied_Target(void) const
{
	if (Class->IsEngineer) {
		return(true);
	}
	return(TarCom != NULL && TarCom->RTTI == RTTI_BUILDING && ((BuildingClass const *)TarCom)->Can_Be_Occupied_By(this));
}


/***********************************************************************************************
 * InfantryClass::What_Action -- Determines what action to perform for the cell specified.     *
 *                                                                                             *
 *    This routine will determine what action to perform if the mouse was clicked on the cell  *
 *    specified. This is just a courier function since the lower level classes actually        *
 *    perform the work. The need for this routine at this level is due to the existence of     *
 *    a similarly named function at this level as well.  C++ namespace rules require this      *
 *    function courier to be in place or an error will result.                                 *
 *                                                                                             *
 * INPUT:   cell  -- The cell that the mouse might be clicked upon.                            *
 *                                                                                             *
 * OUTPUT:  Returns with the action that would be given to this infantry unit if the mouse     *
 *          were clicked at the cell specified.                                                *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/21/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
ActionType InfantryClass::What_Action(Cell const & cell, bool check_fog, bool disallow_force) const
{
	if (!House->Is_Player_Control()) {
		return(ACTION_NONE);
	}

	ActionType action = BASECLASS::What_Action(cell, check_fog, disallow_force);

	/*
	**	If this is a medic, and the cursor's over a friendly infantryman,
	**	execute an action-attack.
	*/
	if (Combat_Damage() < 0 && House->Is_Player_Control()) {
		if (action == ACTION_ATTACK) {
			action = ACTION_GUARD_AREA;
		}
	}

	// A dug-in soldier attacks only ground that its deploy weapon reaches with a clear line (InfantryClass::MouseOverCell, 0x51F800).
	if (Is_Deployed() && (action == ACTION_MOVE
			|| (action == ACTION_ATTACK && (!Class->IsDeployFire || !Is_Close_Enough(&Map[cell], Class->DeployFireWeapon))))) {
		return(ACTION_NOMOVE);
	}

	if (Class->IsJumpJet && (action == ACTION_MOVE || action == ACTION_NOMOVE) && (Map[cell].Is_Near_Tunnel_NW() || Map[cell].Is_Near_Tunnel_ES())) {
		action = ACTION_NONE;
	} else {
		if (action == ACTION_MOVE && Map[cell].Has_Tunnel()) {
			return(Map[cell].Can_Enter_Tunnel(this) ? ACTION_ENTER_TUNNEL : ACTION_NO_ENTER_TUNNEL);
		}
	}

	CellClass * cellptr = &Map[cell];
	BuildingTypeClass * fogged_building = NULL;
	FoggedObjectClass * fogged_object = NULL;

	if (Scen->Special.IsFogOfWar && check_fog && cellptr->FoggedObjects != NULL) {
		for (int i = 0; i < cellptr->FoggedObjects->Count(); i++) {
			fogged_object = (*cellptr->FoggedObjects)[i];
			if (fogged_object->CanDraw && fogged_object->RTTI == RTTI_BUILDING) {
				if (fogged_object->RTTI == RTTI_BUILDING) {
					fogged_building = (BuildingTypeClass *)fogged_object->Records[0].TypeClass;
				} else {
					fogged_building = NULL;
				}
				break;
			}
		}
	}

	if (Class->IsEngineer && fogged_building != NULL && House->Is_Player_Control()) {

		/*
		**	Engineers may repair a destroyed bridge.
		*/
		if (fogged_building->IsBridgeRepairHut) {
			return(Map.Can_Repair_Bridge(fogged_object->Center_Coord()) ? ACTION_GREPAIR : ACTION_NO_GREPAIR);
		}

		if (fogged_building->IsRepairable) {
			return(ACTION_CAPTURE);
		}
	}

	if (action == ACTION_ATTACK && !Is_Weapon_Equipped()) {
		action = ACTION_ATTACK_SUPPORT;
	}

	if (House->Is_Player_Control() && action == ACTION_NONE && !Class->IsJumpJet) {
		action = ACTION_NOMOVE;
	}

	return(action);
}


/***********************************************************************************************
 * InfantryClass::Class_Of -- Returns the class reference for this object.                     *
 *                                                                                             *
 *    This routine will return a reference to the infantry type class object that describes    *
 *    this infantry's characteristics.                                                         *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with a reference to the InfantryTypeClass object associated with this      *
 *          infantry object.                                                                   *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/21/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
ObjectTypeClass const * InfantryClass::Class_Of(void) const
{
	return(Class);
}


/// <summary>
/// Turns this soldier into another infantry type where it stands, as FootClass::Convert_Class describes.
/// </summary>
/// <returns>bool; Did the soldier change type?</returns>
bool InfantryClass::Convert_To(InfantryTypeClass const * type)
{
	bool const was_deployer = Class->IsDeployer;
	bool const changed = Convert_Class(type, [](FootClass & self, TechnoTypeClass const * to) {
		static_cast<InfantryClass &>(self).Class = const_cast<InfantryTypeClass *>(static_cast<InfantryTypeClass const *>(to));
	});
	// A type that does not deploy has no deployed stance to go on with (Phobos).
	if (changed && was_deployer && !Class->IsDeployer && Is_Deployed()) {
		Do_Action(Doing == DO_DEPLOYED_FIRE ? DO_FIRE_WEAPON : DO_STAND_READY, true);
	}
	return(changed);
}


/// <summary>
/// Changes the soldier into the type of Convert.Deploy or Convert.Undeploy as it ends that sequence (Phobos).
/// </summary>
void InfantryClass::Convert_At_Deploy_End(void)
{
	PhobosTechnoKeys const & keys = *Class->TechnoKeys;
	if (Doing == DO_DEPLOY && keys.SoldierDeployType != NULL && !TechnoState->IsDeployConverted) {
		TechnoState->IsDeployConverted = true;
		TechnoState->IsUndeployConverted = false;
		Convert_Foot(this, keys.SoldierDeployType);
	} else if (Doing == DO_UNDEPLOY && keys.SoldierUndeployType != NULL && !TechnoState->IsUndeployConverted) {
		TechnoState->IsUndeployConverted = true;
		TechnoState->IsDeployConverted = false;
		Convert_Foot(this, keys.SoldierUndeployType);
	}
}


/***********************************************************************************************
 * InfantryClass::Read_INI -- Reads units from scenario INI file.                              *
 *                                                                                             *
 *    This routine is used to read all the starting units from the                             *
 *    scenario control INI file. The units are created and placed on the                       *
 *    map by this routine.                                                                     *
 *                                                                                             *
 *    INI entry format:                                                                        *
 *      Housename, Typename, Strength, Cellnum, CellSublocation, Missionname,                  *
 *         Facingnum, Triggername                                                              *
 *                                                                                             *
 * INPUT:   buffer   -- Pointer to the loaded scenario INI file.                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/24/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void InfantryClass::Read_INI(CCINIClass const & ini)
{
	InfantryClass	* infantry;			// Working infantry pointer.
	InfantryType	classid;			// Infantry class.
	char			buf[128];
	char			* validation;
	Dir256 			dir;
	TagTypeClass	* tp;

	int len = ini.Entry_Count(INI_Name);
	for (int index = 0; index < len; index++) {
		char const * entry = ini.Get_Entry(INI_Name, index);

		/*
		**	Get an infantry entry
		*/
		ini.Get_String(INI_Name, entry, NULL, buf, sizeof(buf));
		MapParse::Begin_Line(INI_Name, entry);

		/*
		**	1st token: house name.
		*/
		HouseClass * inhousep = Placed_Object_House(strtok(buf, ","));
		if (inhousep != NULL) {

			/*
			**	2nd token: infantry type name.
			*/
			classid = InfantryTypeClass::From_Name(strtok(NULL, ","));

			if (classid != INFANTRY_NONE) {

				infantry = new InfantryClass(InfantryTypes[classid], inhousep);
				if (infantry != NULL) {

					/*
					**	3rd token: strength.
					*/
					int strength = MapParse::Next_Int();

					/*
					**	4th token: cell #.
					*/
					int x, y;
					if (NewINIFormat >= 4) {
						x = MapParse::Next_Int();
						y = MapParse::Next_Int();
						x = (short)x;
					} else {
						int cellnum = MapParse::Next_Int();
						x = cellnum % 128;
						y = cellnum / 128;
					}
					Cell cell(x, y);
					Coord coord = cell.As_Coord();

					/*
					**	5th token: cell sub-location.
					*/
					int sub = MapParse::Next_Int();
					if (!MapParse::Index_Fits(sub, ARRAY_SIZE(StoppingCoordAbs), "sub-cell")) {
						sub = 0;
					}
					coord = Coord_Whole(coord) + StoppingCoordAbs[sub];

					/*
					**	Fetch the mission and facing.
					*/
					MissionType mission = MissionClass::Mission_From_Name(strtok(NULL, ","));
					validation = strtok(NULL, ",");
					if (validation) {
						dir = (Dir256)atoi(validation);
					} else {
						dir = DIR_N;
					}

					validation = strtok(NULL, ",");
					if (validation) {
						tp = TagTypeClass::From_Name(validation);
						if (tp != NULL) {
							TagClass * tt = Find_Or_Make(tp);
							if (tt != NULL) {
								infantry->Attach_Tag(tt);
							}
						}
					}

					validation = strtok(NULL, ",");
					if (validation) {
						infantry->Veterancy.From_Integer(atoi(validation));
					}

					validation = strtok(NULL, ",");
					if (validation) {
						infantry->Group = atoi(validation);
					}

					validation = strtok(NULL, ",");
					if (validation) {
						infantry->IsOnBridge = atoi(validation) != 0;
						if (infantry->IsOnBridge) {
							coord.Z = Map.Get_Height_GL(coord) + BRIDGE_LEPTON_HEIGHT;
						} else {
							coord.Z = Map.Get_Height_GL(coord);
						}
					}

					validation = strtok(NULL, ",");
					if (validation) {
						infantry->IsTeamRecruitable = atoi(validation) != 0;
					}

					validation = strtok(NULL, ",");
					if (validation) {
						infantry->IsAutocreateRecruitable = atoi(validation) != 0;
					}

					if (&Map[coord] != &BlubCell && infantry->Unlimbo(coord, dir)) {
						infantry->Strength = infantry->Class->MaxStrength * (strength / 256.0);
						if (infantry->Strength > infantry->Class->MaxStrength-3) infantry->Strength = infantry->Class->MaxStrength;
						if (infantry->Strength < 1) infantry->Strength = 1;
						if (Session.Type == GAME_NORMAL || infantry->House->Is_Human_Player()) {
							infantry->Assign_Mission(mission);
							infantry->Commence();
						} else {
							infantry->Enter_Idle_Mode();
						}
					} else {

						/*
						**	If the infantry could not be unlimboed, then this is a big error.
						**	Delete the infantry.
						*/
						delete infantry;
					}
				}
			}
		}
	}
}


/***********************************************************************************************
 * InfantryClass::Write_INI -- Store the infantry to the INI database.                         *
 *                                                                                             *
 *    This will store all the infantry objects to the INI database specified.                  *
 *                                                                                             *
 * INPUT:   ini   -- Reference to the INI database to store the infantry data to.              *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/03/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void InfantryClass::Write_INI(CCINIClass & ini)
{
	/*
	**	First, clear out all existing infantry data from the ini file.
	*/
	ini.Clear(INI_Name);

	/*
	**	Write the infantry data out.
	*/
	for (int index = 0; index < Infantry.Count(); index++) {
		InfantryClass * infantry = Infantry[index];
		if (!infantry->IsInLimbo) {
			char	uname[10];
			char	buf[128];

			sprintf(uname, "%d", index);
			sprintf(buf, "%s,%s,%d,%d,%d,%d,%s,%d,%s,%d,%d,%d,%d,%d",
					(char const *)infantry->House->Class->IniName,
					(char const *)infantry->Class->IniName,
					int(infantry->HealthRatio*256),
					infantry->PositionCell.X,
					infantry->PositionCell.Y,
					CellClass::Spot_Index(infantry->PositionCoord),
					MissionClass::Mission_Name((infantry->Mission == MISSION_NONE) ?
						infantry->MissionQueue : infantry->Mission),
					infantry->PrimaryFacing.Current().As_Dir256(),
					infantry->Tag != NULL ? (char const *)infantry->Tag->Class->IniName : "None",
					infantry->Veterancy.To_Integer(),
					infantry->Group,
					infantry->IsOnBridge,
					infantry->IsTeamRecruitable,
					infantry->IsAutocreateRecruitable
				);
			ini.Put_String(INI_Name, uname, buf);
		}
	}
}


/***********************************************************************************************
 * InfantryClass::Fear_AI -- Process any fear related affects on this infantry.                *
 *                                                                                             *
 *    Use this routine to handle the fear logic for this infantry. It will slowly increase     *
 *    the bravery of the infantry as well as cause it to stand up or lie down as appropriate.  *
 *    It will even handle the special fraidy cat logic for civilian infantry.                  *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Only call this once per game logic loop per infantry unit.                      *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void InfantryClass::Fear_AI(void)
{
	bool const deployed = Is_Digging_In();

	/*
	**	After a time, the infantry will gain courage.
	*/
	if (Fear > 0) {

		if (!Class->IsFearless) {
			Fear--;
		}

		/*
		**	When an armed civilian becomes unafraid, he will then reload
		**	another clip into his pistol.
		*/
		if (Fear == 0 && Ammo == 0 && Is_Weapon_Equipped()) {
			Ammo = Class->MaxAmmo;
		}

		/*
		**	Stand up if brave and lie down if afraid. A Fraidycat never lies down; it scatters instead.
		*/
		if (IsProne) {
			if (Fear < FEAR_ANXIOUS && !deployed) {
				Do_Action(DO_GET_UP);
			}
		} else  {

			/*
			**	Drop to the ground if anxious. Don't drop to the ground while moving
			**	and the special elite flag is active.
			*/
			if (Fear >= FEAR_ANXIOUS && !Class->IsFraidyCat && !deployed && (!House->Is_Human_Player() || ((NavCom == NULL && !Locomotion->Is_Moving())))) {
				Do_Action(DO_LIE_DOWN);
			}
		}
	}

	/*
	**	When in darkness or in doubt,
	**	run in circles, scream, and shout.
	*/
	if (Class->IsFraidyCat && Fear > FEAR_ANXIOUS && !deployed && !IsFalling && !Locomotion->Is_Moving() && NavCom == NULL) {
		Scatter(COORD_NONE, true);
	}
}


/***********************************************************************************************
 * InfantryClass::Edge_Of_World_AI -- Detects when infantry has left the map.                  *
 *                                                                                             *
 *    This routine will detect when the infantry has left the edge of the world and will       *
 *    delete it as necessary.                                                                  *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Was the infantry unit deleted by this routine?                               *
 *                                                                                             *
 * WARNINGS:   Be sure the check the return value and if true, abort any further processing    *
 *             for this infantry unit.                                                         *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool InfantryClass::Edge_Of_World_AI(void)
{
	/*
	**	Delete this unit if it finds itself off the edge of the map and it is in
	**	guard or other static mission mode.
	*/
	if (Team != NULL && IsLocked) Team->IsLeaveMap = true;

	if (Team == NULL && Mission == MISSION_GUARD && !Map.In_Radar(PositionCoord)) {
		Stun();
		Delete_Me();
		return(true);
	}
	return(false);
}


/// <summary>
/// Tells whether this soldier can drive off the vehicle (Ares CanDrive): the soldier's type has CanDrive=yes, and the
/// vehicle belongs to another house whose country can be driven from and is itself CanBeDriven. A train cannot be driven.
/// </summary>
/// <param name="object">The object under consideration.</param>
bool InfantryClass::Can_Drive(AbstractClass const * object) const
{
	if (!Class->IsCanDrive || object == NULL || !object->Is_Techno() || object->RTTI == RTTI_BUILDING) {
		return(false);
	}
	TechnoClass const * const vehicle = static_cast<TechnoClass const *>(object);
	if (!vehicle->Considered_Vehicle()) {
		return(false);
	}
	return(vehicle->House != House && vehicle->House->Class->Can_Be_Driven() && vehicle->TClass->IsCanBeDriven && !vehicle->TClass->IsTrain);
}


/// <summary>
/// Tells whether this soldier takes the object over by entering it, as a vehicle thief or a CanDrive soldier does.
/// </summary>
/// <param name="object">The vehicle the soldier is sent to, or NULL.</param>
bool InfantryClass::Is_Vehicle_Captor(AbstractClass const * object) const
{
	return(Class->IsVehicleThief || Can_Drive(object));
}


/// <summary>
/// Tells whether this vehicle thief may not take the vehicle because a mind controller holds it and the thief's type
/// has VehicleThief.BreakMindControl=no (Ares).
/// </summary>
bool InfantryClass::Is_Theft_Refused(TechnoClass const * vehicle) const
{
	return(Class->IsVehicleThief && !Class->IsVehicleThiefBreakMindControl && vehicle != NULL && vehicle->MindControlledBy != NULL);
}


/// <summary>
/// Tells whether this soldier may go and take the vehicle over: it is a vehicle thief the vehicle's type allows and no
/// mind controller keeps from it, or a CanDrive soldier that Can_Drive accepts. The vehicle must belong to a house that
/// is no ally.
/// </summary>
bool InfantryClass::Can_Take_Vehicle(TechnoClass const * vehicle) const
{
	if (vehicle == NULL || !vehicle->IsActive || vehicle->IsInLimbo || vehicle->Strength <= 0 || vehicle->RTTI == RTTI_BUILDING
			|| !vehicle->Considered_Vehicle() || House->Is_Ally(vehicle)) {
		return(false);
	}
	if (Class->IsVehicleThief) {
		return(!vehicle->TClass->IsTrain && vehicle->TClass->IsVehicleThiefAllowed && !Is_Theft_Refused(vehicle));
	}
	return(Can_Drive(vehicle));
}


/// <summary>
/// Frees a vehicle this thief is about to take from the mind controller that holds it, so the controller keeps no link
/// to it (Ares VehicleThief.BreakMindControl). The vehicle first returns to the house it was taken from.
/// </summary>
void InfantryClass::Break_Mind_Control_For_Theft(TechnoClass * vehicle) const
{
	if (Class->IsVehicleThief && vehicle->MindControlledBy != NULL && vehicle->MindControlledBy->CaptureManager) {
		vehicle->MindControlledBy->CaptureManager->Free_Unit(vehicle);
	}
}


/// <summary>
/// Handles a thief stealing the vehicle it has been sent after.
/// A thief that gets close enough to an enemy vehicle on its own level captures the
/// vehicle outright and is consumed in the process. Failing that, the thief keeps
/// chasing, re-aiming itself whenever the vehicle wanders away from where it was
/// headed.
/// </summary>
/// <returns>bool; Was the vehicle stolen, and this infantry consumed doing it?</returns>
bool InfantryClass::Theft_AI(void)
{
	if (!Class->IsThief) return(false);
	if (NavCom == NULL) return(false);
	if (NavCom->RTTI != RTTI_UNIT) return(false);

	UnitClass * unit = (UnitClass *)NavCom;
	if (House->Is_Ally(unit)) return(false);

	Coord coord = unit->Destination_Coord();
	int z = coord.Z;
	coord = Center_Coord();

	/*
	 * If the thief is close enough to the vehicle (and on the same level),
	 * then capture the vehicle outright.
	 */
	if (abs(z - coord.Z) < LEVEL_LEPTON_H) {
		if (Distance_To(unit) < CELL_LEPTON / 2) {
			if (unit->Tag != NULL) {
				unit->Tag->Spring(TEVENT_PLAYER_ENTERED, this);
			}
			unit->Transmit_Message(RADIO_OVER_OUT);
			unit->Detach_All(false);
			if (Tag != NULL && Tag->Is_To_Inherit()) {
				unit->Attach_Tag(Tag);
			}
			unit->Captured(House);
			unit->EnteredByInfType = Class->HeapID;
			Delete_Me();
			return(true);
		}
	}

	/*
	 * The vehicle is too far away to capture. Keep chasing it down unless
	 * the thief is already heading toward it.
	 */
	if (Distance_To(unit) < 2 * CELL_LEPTON) {
		if (Coord(Locomotion->Destination()) != COORD_NONE) {
			if (unit->Distance(Coord(Locomotion->Destination())) <= CELL_LEPTON / 2) {
				return(false);
			}
		}
		Assign_Destination(NavCom);
	} else {
		if (Coord(Locomotion->Destination()) != COORD_NONE) {
			if (unit->Destination_Coord().As_Cell() == Coord(Locomotion->Destination()).As_Cell()) {
				return(false);
			}
		}
	}
	Assign_Destination(NavCom);
	return(false);
}


/***********************************************************************************************
 * InfantryClass::Firing_AI -- Handles firing and combat AI for the infantry.                  *
 *                                                                                             *
 *    This will examine the infantry and determine what firing action is required. It will     *
 *    search for targets, starting firing animations, and launch bullets as necessary.         *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Only call this routine once per infantry per game logic loop.                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void InfantryClass::Firing_AI(void)
{
	if (!IsFiring) {
		FiringState.Resume_Sequence();
	}

	if (TarCom != NULL) {
		int primary = What_Weapon_Should_I_Use(TarCom);
		bool const fires_second = Class->Unit.Armament.IsMultiWeapon ? Class->Is_Second_Weapon(primary) : primary != 0;

		if (!IsFiring) {
			switch (Can_Fire(TarCom, primary)) {
				case FIRE_ILLEGAL:
					if (Combat_Damage(primary) < 0) {
						ObjectClass * targ = dynamic_cast<ObjectClass *>(TarCom);
						if (Can_Heal(targ)) {
							if (targ->HealthRatio >= Rule->ConditionGreen) {
								Assign_Target(NULL);
							}
						} else {
							Assign_Target(NULL);
						}
					}
					break;

				// An infantryman decloaks at any range, as the infantry firing update (0x5206B0) does on fire error 9.
				case FIRE_CLOAKED:
					Do_Uncloak();
					break;

				case FIRE_OK:
					/*
					**	Start firing animation.
					*/
					if (Is_JumpJet()) {
						Do_Action(DO_FIREFLY);
					} else if (Class->AirstrikeTeam > 0 && (Doing == DO_SECONDARY_FIRE || Doing == DO_SECONDARY_PRONE)) {
						// A soldier with an airstrike that holds its secondary pose rewinds it, so it launches again (0x52087A).
						Set_Stage(0);
					} else {
						// A secondary weapon plays SecondaryProne when the soldier is prone and the art has it, else SecondaryFire when the
						// art has that, even if the soldier is prone (InfantryClass 0x5206B0).
						DoType fire = IsProne ? DO_FIRE_PRONE : DO_FIRE_WEAPON;
						if (fires_second) {
							if (IsProne && Class->DoControls[DO_SECONDARY_PRONE].Count > 0) {
								fire = DO_SECONDARY_PRONE;
							} else if (Class->DoControls[DO_SECONDARY_FIRE].Count > 0) {
								fire = DO_SECONDARY_FIRE;
							}
						}
						Do_Action(fire);
					}

					IsFiring = true;
					PrimaryFacing.Set(Direction(TarCom));

					/*
					**	If the target is in range, and the NavCom is the same, then just
					**	stop and keep firing.
					*/
					if (TarCom == NavCom) {
						Set_Ref(this, NavCom, NULL);
						Path[0] = FACING_NONE;
					}
					break;
			}
		}

		/*
		**	If in the middle of firing animation, then only
		**	process that. Infantry cannot fire and move simultaneously.
		**	At some point in the firing animation process, a projectile
		**	will be launched. When the required animation frames have
		**	been completed, the firing animation stops.
		*/
		int firestage = Class->FireLaunch;
		if (IsProne) firestage = Class->ProneLaunch;
		if (fires_second) {
			if (IsProne) {
				if (Class->DoControls[DO_SECONDARY_PRONE].Count > 0) firestage = Class->SecondaryProneLaunch;
			} else if (Class->DoControls[DO_SECONDARY_FIRE].Count > 0) {
				firestage = Class->SecondaryLaunch;
			}
		}
		if (Doing == DO_SECONDARY_FIRE || Doing == DO_SECONDARY_PRONE) {
			// A short secondary sequence launches on its last frame at the latest.
			if (firestage >= Class->DoControls[Doing].Count) firestage = Class->DoControls[Doing].Count - 1;
		}

		bool is_waiting = false;
		if (IsFiring) {
			WeaponTypeClass const * const weapon = Get_Class_Weapon_Data(primary)->Weapon;
			if (weapon != NULL) {
				int const first = firestage;
				int next = 0;
				if (weapon->Keys.IsBurstInSequence) {
					firestage += FiringState.Burst_Stage(*weapon, BurstIndex, next);
				}
				bool const at_stage = Fetch_Stage() == firestage;
				is_waiting = FiringState.Is_Sequence_Delayed(*this, *weapon, primary, at_stage);

				// A shot that would come after the sequence is not fired: the soldier rearms, and starts the burst over.
				if (at_stage && !is_waiting && weapon->Keys.IsBurstInSequence && first + next > Class->DoControls[Doing].Count) {
					FiringState.IsRearmForced = true;
				}
			}
		}

		if (IsFiring && !is_waiting && Fetch_Stage() == firestage) {

			primary = What_Weapon_Should_I_Use(TarCom);
			if (Can_Fire(TarCom, primary) == FIRE_OK) {
				Fire_Shots_At(TarCom, primary);
			} else {
				IsFiring = false;
				if (IsProne) {
					Do_Action(DO_PRONE);
				} else {
					Do_Action(DO_STAND_READY);
				}
			}

			const WeaponDataStruct * wdata = Get_Class_Weapon_Data(0);
			if (TarCom != NULL && wdata->Weapon->MaxSpeed < Rule->Incoming) {
				Map[TarCom->Center_Coord()].Incoming(PositionCoord, true);
			}
		}
	} else {
		IsFiring = false;
	}
}


/***********************************************************************************************
 * InfantryClass::Doing_AI -- Handles the animation AI processing.                             *
 *                                                                                             *
 *    Infantry can be in one of many different animation sequences. At the conclusion of each  *
 *    sequence, the infantry will quite likely transition to a new animation state. This       *
 *    routine handles detecting when that trasition should occur and starting the infantry     *
 *    into its new state.                                                                      *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Only call this routine once per infantry unit per game logic loop.              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void InfantryClass::Doing_AI(void)
{
	if (Doing != DO_DEPLOY && Doing != DO_UNDEPLOY) {
		TechnoState->IsDeployConverted = false;
		TechnoState->IsUndeployConverted = false;
	}

	// Crossing between land and water restarts the current sequence so that its wet or dry form is shown.
	if (Class->MZone == MZONE_AMPHIBIOUS_DESTROYER && Doing != DO_NOTHING && LandState != 2 && (Is_Amphibian_On_Land() ? 1 : 0) != LandState) {
		DoType dry = Doing;
		switch (Doing) {
			case DO_SWIM:
				dry = DO_WALK;
				break;

			case DO_TREAD:
				dry = DO_STAND_READY;
				break;

			case DO_WET_IDLE1:
				dry = DO_IDLE1;
				break;

			case DO_WET_IDLE2:
				dry = DO_IDLE2;
				break;

			case DO_WET_ATTACK:
				dry = DO_FIRE_WEAPON;
				break;

			default:
				break;
		}
		Do_Action(dry, true);
	}

	// A soldier that holds its firing frame has not finished the sequence, even on its last frame.
	if (Doing == DO_NOTHING || (Fetch_Stage() >= Class->DoControls[Doing].Count && !FiringState.Is_Sequence_Paused())) {
		Convert_At_Deploy_End();

		// A soldier that has just dug in soon looks for a target (0x520B57).
		if (Doing == DO_DEPLOY) {
			Shorten_Targeting_Delay();
		}
		if (!Class->IsDeployedCrushable) {
			if (Doing == DO_DEPLOY) {
				IsDugInSafe = true;
			} else if (Doing == DO_UNDEPLOY) {
				IsDugInSafe = false;
			}
		}

		switch (Doing) {
			default:
				if (ProneStruggleTimer == 0) {
					if (Doing != DO_NOTHING && Class->DoControls[Doing].Facing != FACING_NONE) {
						PrimaryFacing.Set(Class->DoControls[Doing].Facing);
					}

					if (Locomotion->Is_Moving() && Speed > 0.1) {
						if (IsProne) {
							Do_Action(DO_CRAWL, true);
						} else {
							Do_Action(DO_WALK, true);
						}
					} else if (!Locomotion->Is_Moving() && (Doing == DO_SECONDARY_FIRE || Doing == DO_SECONDARY_PRONE) && Class->AirstrikeTeam > 0 && TarCom != NULL) {
						// A soldier of a type with AirstrikeTeam keeps its secondary pose while it has a target. Do_Action
						// leaves the sequence that is already playing alone, so the pose keeps cycling rather than rewinding.
						Do_Action(IsProne ? DO_SECONDARY_PRONE : DO_SECONDARY_FIRE, true);
						IsFiring = false;
					} else {
						if (IsProne) {
							Do_Action(DO_PRONE, true);
						} else {
							Do_Action(DO_STAND_READY, true);
						}
					}
				}
				break;

			case DO_STRUGGLE:
				if (ProneStruggleTimer == 0) {
					Do_Action(DO_PRONE, true);
				}
				break;

			case DO_GUN_DEATH:
			case DO_EXPLOSION_DEATH:
			case DO_EXPLOSION2_DEATH:
			case DO_GRENADE_DEATH:
			case DO_FIRE_DEATH:
				if (Fetch_Stage() >= Class->DoControls[Doing].Count) {
					// As gamemd's FUN_00520AE0: the type's own bodies, else the shared list unless NotHuman=yes.
					if (Class->DeadBodies.Count() > 0) {
						new AnimClass(Class->DeadBodies.Pick(Scen->RandomNumber), Center_Coord());
					} else if (!Class->IsNotHuman && Rule->DeadBodies.Count() > 0) {
						new AnimClass(Rule->DeadBodies.Pick(Scen->RandomNumber), Center_Coord());
					}
					Delete_Me();
				}
				break;

			// A soldier that crashed in the air falls once its first air death sequence has played out (FUN_00520AE0).
			case DO_AIR_DEATH_START:
				if (Fetch_Stage() >= Class->DoControls[Doing].Count) {
					Do_Action(DO_AIR_DEATH_FALLING, true);
				}
				break;

			// No body and no random draw: gamemd's FUN_00520AE0 only removes the soldier for these sequences.
			case DO_WET_DIE1:
			case DO_WET_DIE2:
			case DO_AIR_DEATH_FINISH:
				if (Fetch_Stage() >= Class->DoControls[Doing].Count) {
					Delete_Me();
				}
				break;
		}
	}

	// A paradropped soldier stands ready as soon as it lands, whatever frame its Paradrop sequence is at
	// (FUN_00520AE0).
	if (Doing == DO_PARADROP && !IsFalling) {
		Do_Action(DO_STAND_READY, true);
	}

	// Frame sounds are checked even after a death sequence has removed the soldier, as in
	// gamemd's FUN_00520AE0. They are audio only and never read back by the simulation.
	if (Doing != DO_NOTHING && Has_Changed()) {
		SequenceSoundStruct const & sounds = Class->DoSounds[Doing];
		int const length = std::max(Class->DoControls[Doing].Count, 1);
		for (int i = 0; i < sounds.Count; i++) {
			if (Fetch_Stage() % length == sounds.Frame[i]) {
				Sound_Effect_Fixed(sounds.Sound[i], PositionCoord);
			}
		}
	}
}


/***********************************************************************************************
 * InfantryClass::Movement_AI -- This routine handles all infantry movement logic.             *
 *                                                                                             *
 *    It examines the infantry state and determines what movement action should be initiated   *
 *    or processed. It handles the actual movement of the infantry as well as any path finding *
 *    or infantry startup logic.                                                               *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Only call this routine once per infantry unit per game logic loop.              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void InfantryClass::Movement_AI(void)
{
	/*
	**	Special hack check to ensure that infantry will never get stuck in a movement order if
	**	there is no place to go.
	*/
	if (Mission == MISSION_MOVE && NavCom == NULL && !Locomotion->Is_Moving()) {
		Enter_Idle_Mode();
	}

	if (Mission == MISSION_MOVE && NavCom != NULL && !Locomotion->Is_Moving()) {
		Assign_Destination(NavCom);
		Set_Speed(1.0);
	}

	if (NavCom != NULL) {
		Cell cell = NavCom->Destination_Coord().As_Cell();

		/*
		**	Double check to make sure it doesn't have a movement destination into a zone
		**	that it can't travel to. In such a case, abort the movement process by clearing
		**	the navigation computer.
		*/
		if ((!IsZoneCheat || Can_Enter_Cell(Get_Target_Cell_Ptr()) != MOVE_NO) && !Locomotion->Is_Moving() && !IsTethered && NavCom != NULL && IsLocked && !Map.Is_Same_Cell_Zone(Destination_Coord().As_Cell(), cell, Class->MZone, Is_Moving_Onto_Bridge(), Map[cell].IsUnderBridge, Is_Allowed_To_Leave_Map())) {
// hack: if it's tanya, spy, or engineer, let 'em move there anyway.
			if (!Class->IsCapture && Mission != MISSION_ENTER) {
				Assign_Destination(NULL);
			}
		}
	}

	if (Locomotion->Is_Really_Moving_Now()) {
		if (Is_JumpJet()) {
			if (!IsFiring) {
				if (Speed > 0.8) {
					Do_Action(DO_FLY);
				} else {
					Do_Action(DO_HOVER);
				}
			}
		} else {
			if (IsProne) {
				Do_Action(DO_CRAWL);
			} else {
				Do_Action(DO_WALK);
			}
		}
	} else {
		// As gamemd's FUN_00520F40: a stopped soldier resets only Walk, Fly, Hover, Crawl and Swim, and Swim stops into Tread.
		if (Doing == DO_WALK || Doing == DO_FLY || Doing == DO_HOVER) {
			Do_Action(DO_STAND_READY);
		}
		if (Doing == DO_SWIM) {
			Do_Action(DO_TREAD);
		}
		if (Doing == DO_CRAWL) {
			Do_Action(DO_PRONE);
		}
	}
}


/***********************************************************************************************
 * InfantryClass::Get_Image_Data -- Fetches the image data for this infantry unit.             *
 *                                                                                             *
 *    The image data for the infantry differs from normal if this is a spy. A spy always       *
 *    appears like a minigunner to the non-owning players.                                     *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to the image data to use for this infantry soldier.         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/06/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void const * InfantryClass::Get_Image_Data(void) const
{
	if (Doing == DO_STRUGGLE && Rule->WebbedInfantry != NULL) {
		return(Rule->WebbedInfantry->Get_Image_Data());
	}
	if (Is_Shown_In_Disguise()) {
		return(DisguiseType->ImageData);
	}
	if (!IsOwnedByPlayer && Class->IsDisguised && Rule->Disguise != NULL) {
		return(Rule->Disguise->ImageData);
	}
	return(BASECLASS::Get_Image_Data());
}


/***********************************************************************************************
 * InfantryClass::Is_Ready_To_Random_Anima -- Checks to see if it is ready to perform an idle  *
 *                                                                                             *
 *    This routine will examine this infantry and determine if it is allowed and ready to      *
 *    perform an idle animation. The conditions under which idle animations can be performed   *
 *    are restrictive. Hence this routine.                                                     *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Is this infantry ready to do an idle animation?                              *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/01/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool InfantryClass::Is_Ready_To_Random_Animate(void) const
{
	/*
	**	See if the base classes (more rudimentary checking) determines that idle animations
	**	cannot occur. If they cannot, then return with the failure code.
	*/
	if (!BASECLASS::Is_Ready_To_Random_Animate()) {
		return(false);
	}

	if (Is_Deployed()) {
		return(false);
	}

	/*
	**	When the infantry is walking or otherwise engauged in travel, it won't idle animate.
	*/
	if (Locomotion->Is_Moving()) {
		return(false);
	}

	/*
	**	When prone, idle animations cannot occur. This is primarily because there are no prone
	**	idle animations.
	*/
	if (IsProne) {
		return(false);
	}

	/*
	**	When firing, the infantry should not perform any idle animations.
	*/
	if (IsFiring) {
		return(false);
	}

	/*
	**	Only if the infantry is in guard, ready or tread stance is idle animations allowed. This is
	**	because the idle animations start and end with these frames. Tread is the ready stance in
	**	water, and gamemd allows it too (InfantryClass::IsItTimeForIdleActionYet, 0x5216D0).
	*/
	if (Doing != DO_STAND_GUARD && Doing != DO_STAND_READY && Doing != DO_TREAD) {
		return(false);
	}

	/*
	**	Since no reason was found to indicate it is not a good time to idle
	**	animate, then it must be a good time to do so.
	*/
	return(true);
}


/***********************************************************************************************
 * InfantryClass::Paradrop -- Handles paradropping infantry.                                   *
 *                                                                                             *
 *    This routine will paradrop this soldier at the location specified. It will cause the     *
 *    soldier to hunt if controlled by the computer and to guard if controlledy by the         *
 *    human.                                                                                   *
 *                                                                                             *
 * INPUT:   coord -- The coordinate to paradrop the soldier to.                                *
 *                                                                                             *
 * OUTPUT:  bool; Was the paradrop successful?                                                 *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/19/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool InfantryClass::Paradrop(Coord const & coord)
{
	if (BASECLASS::Paradrop(coord)) {
		Do_Action(DO_PARADROP, true);
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * InfantryClass::Set_Occupy_Bit -- Sets the occupy bit cell and bit pos                       *
 *                                                                                             *
 * INPUT:      CELL      - the cell we are setting the bit in                                  *
 *                                                                                             *
 *               int      - the spot index we are setting the bit for                          *
 *                                                                                             *
 * OUTPUT:     none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/08/1995 PWG : Created.                                                                 *
 *=============================================================================================*/
void InfantryClass::Set_Occupy_Bit(Coord const & coord)
{
	int spot_index = CellClass::Spot_Index(coord);
	CellClass & cell = Map[coord];
	if (Map.Get_Height_GL(coord) + BRIDGE_LEPTON_HEIGHT <= coord.Z && cell.IsUnderBridge) {

		/*
		**	Set the occupy position for the spot that we passed in
		*/
		cell.BridgeFlag.Composite |= (1 << spot_index);

		/*
		**	Record the type of infantry that now owns the cell
		*/
		cell.BridgeInfType = Owner();
	} else {

		/*
		**	Set the occupy position for the spot that we passed in
		*/
		cell.Flag.Composite |= (1 << spot_index);

		/*
		**	Record the type of infantry that now owns the cell
		*/
		cell.InfType = Owner();
	}
}


/// <summary>
/// Does a soldier still hold a spot on the ground of this cell? The spots a tree fills are left out. gamemd counts them
/// (0x521850), so there a cell with a tree stayed with the last soldier's house for good, and enemy soldiers stopped before it.
/// </summary>
static bool Soldiers_Hold_Ground(CellClass const & cell)
{
	unsigned char spots = cell.Flag.Composite & 0x1C;
	TerrainClass const * const terrain = spots != 0 ? cell.Cell_Terrain() : NULL;
	if (terrain != NULL) {
		spots &= ~terrain->Occupied_Spots(cell);
	}
	return(spots != 0);
}


/***************************************************************************
 * InfantryClass::Clear_Occupy_Bit -- Clears occupy bit and given cell     *
 *                                                                         *
 * INPUT:                                                                  *
 *                                                                         *
 * OUTPUT:                                                                 *
 *                                                                         *
 * WARNINGS:                                                               *
 *                                                                         *
 * HISTORY:                                                                *
 *   06/08/1995 PWG : Created.                                             *
 *=========================================================================*/
void InfantryClass::Clear_Occupy_Bit(Coord const & coord)
{
	int spot_index = CellClass::Spot_Index(coord);
	CellClass &cell = Map[coord];
	int height = Map.Get_Height_GL(coord);

	if (height + BRIDGE_LEPTON_HEIGHT <= coord.Z && cell.IsUnderBridge) {

		/*
		**	Clear the occupy bit for the infantry in that cell
		*/
		cell.BridgeFlag.Composite &= ~(1 << spot_index);

		/*
		**	If he was the last infantry recorded in the cell then
		**	remove the infantry ownership flag.
		*/
		if (!(cell.BridgeFlag.Composite & 0x1C)) {
			cell.BridgeInfType = HOUSE_NONE;
		}

	} else {

		/*
		**	Clear the occupy bit for the infantry in that cell
		*/
		cell.Flag.Composite &= ~(1 << spot_index);

		/*
		**	If he was the last infantry recorded in the cell then
		**	remove the infantry ownership flag.
		*/
		if (!Soldiers_Hold_Ground(cell)) {
			cell.InfType = HOUSE_NONE;
		}
	}
}


/// <summary>
/// Reads this infantry back in from the save game stream.
/// The soldier is withdrawn from the target tracker under the identity it is carrying now,
/// since the one it is about to be given is the one it was saved with. Post_Load enters it
/// again once that identity has arrived.
/// </summary>
/// <returns>bool; Was the record read whole?</returns>
bool InfantryClass::Load(SaveStreamClass & stream)
{
	TargetTracker.Remove_Index(Fetch_ID());
	return(BASECLASS::Load(stream));
}


/// <summary>
/// Lists the members this infantry carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void InfantryClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	stream.Serialize(Class);
	stream.Serialize(Doing);
	stream.Serialize(Comment);
	stream.Serialize(Fear);
	stream.Serialize(IsTechnician);
	stream.Serialize(IsStoked);
	stream.Serialize(IsProne);
	stream.Serialize(IsZoneCheat);
	stream.Serialize(WasSelected);
	stream.Serialize(ShouldDeploy);
	stream.Serialize(IsDugInSafe);
	stream.Serialize(LandState);
	stream.Serialize(ProneStruggleTimer);
	stream.Serialize(LookTimer);
}


/// <summary>
/// Enters this infantry in the target tracker under the identity it was saved with.
/// </summary>
void InfantryClass::Post_Load(void)
{
	BASECLASS::Post_Load();

	TargetTracker.Add_Index(Fetch_ID(), this);
}


/// <summary>
/// Stops the walking or crawling animation.
/// The locomotion code calls this routine when the infantry comes to rest, so that the
/// soldier does not carry on marching in place.
/// </summary>
void InfantryClass::Stop_Movement_Animation(void)
{
	if (Doing == DO_CRAWL || Doing == DO_WALK || Doing == DO_SWIM) {
		Doing = DO_NOTHING;
	}
}


/// <summary>
/// Is the infantry ready to be given something new to do?
/// The mission logic uses this routine to find a safe moment to change the infantry's
/// orders. A soldier that is firing, falling, or partway through an animation that
/// must not be cut short will refuse until it is finished.
/// </summary>
/// <returns>bool; Can the infantry be handed a new order right now?</returns>
bool InfantryClass::Ready_To_Commence(void)
{
	if (CurrentMission != MISSION_STICKY && CurrentMission != MISSION_RESCUE) {
		if (!IsFiring && !IsFalling) {
			if (Is_Order_Held_By_Move() && Mission != MISSION_GUARD && Mission != MISSION_HUNT && (Mission != MISSION_ATTACK || TarCom)) {
				return(false);
			}
			if (Doing == DO_NOTHING || InfantryClass::MasterDoControls[Doing].Interrupt) {
				return(true);
			}
		}
	}
	return(false);
}


/// <summary>
/// Frightens this infantry as much as it can be frightened.
/// Types flagged as fearless, and veterans who have earned the fearless ability, pay
/// this routine no attention at all.
/// </summary>
void InfantryClass::Start_Fear(void)
{
	if (!Class->IsFearless && !Has_Ability(ABILITY_FEARLESS)) {
		Fear = FEAR_MAXIMUM;
	}
}


/// <summary>
/// Clears any fear this infantry is feeling.
/// Use this routine to bring a cowering soldier back to its senses immediately, rather
/// than waiting for its nerve to recover on its own.
/// </summary>
void InfantryClass::Stop_Fear(void)
{
	if (!Class->IsFearless) {
		Fear = FEAR_NONE;
	}
}


/// <summary>
/// Performs one of the infantry's idle animations.
/// This routine is used by the random animation logic to give a soldier that has been
/// standing around too long something to do with itself.
/// </summary>
/// <param name="which">The idle animation variation to perform.</param>
void InfantryClass::Do_Idle(int which)
{
	switch (which) {
		case 0:
		default:
			Do_Action(DO_IDLE1);
			break;
		case 1:
			Do_Action(DO_IDLE2);
			break;
	}
}


/// <summary>
/// Submits this infantry's state to the game checksum.
/// The multiplayer sync check uses this routine to prove that every machine agrees
/// about the object. Only the members that steer the game logic are submitted.
/// </summary>
/// <param name="crc">The checksum engine to submit the values to.</param>
void InfantryClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);
	crc(Doing);
	crc((int)Comment);
	crc(Fear);
	crc(IsTechnician);
	crc(IsStoked);
	crc(IsProne);
	crc(IsZoneCheat);
	crc(WasSelected);
	crc(ShouldDeploy);
	crc(IsDugInSafe);
}


/// <summary>
/// Fetches the point this infantry fires from, as gamemd's InfantryClass::GetFLH (0x523250) does.
/// A passenger of an open-topped transport fires from its seat on that transport. Any other
/// infantry fires from the mounting of its own weapon.
/// </summary>
/// <param name="which">The weapon slot to fetch the mounting for.</param>
/// <param name="base">Ignored. gamemd's InfantryClass::GetFLH (0x523250) does not read its BaseCoords argument.</param>
/// <returns>Returns with the coordinate the projectile should be created at.</returns>
Coord InfantryClass::Turret_Coord(int which, TPoint3D<int> /* base */) const
{
	if (IsInOpenToppedTransport && Transporter != NULL) {
		int const seat = Transporter->Passenger_Seat(this);
		if (seat != 0) {
			return(Transporter->Turret_Coord(-seat));
		}
	}
	return(TechnoClass::Turret_Coord(which));
}


/// <summary>
/// Fetches the speed this infantry should be moving at.
/// Going prone changes the pace. The types that crawl are slowed down by it, while the
/// types that merely duck actually cover ground faster than they do upright.
/// </summary>
/// <returns>Returns with the movement speed to use.</returns>
int InfantryClass::Current_Speed(void)
{
	int speed = BASECLASS::Current_Speed();
	std::optional<double> const & pace = Class->IsCrawling ? Rule->UnitDefault.General.CrawlSpeed : Rule->UnitDefault.General.DuckedSpeed;
	if (IsProne && (Class->Unit.Motion.ProneSpeed || pace)) {
		speed = (int)((double)speed * (Class->Unit.Motion.ProneSpeed ? *Class->Unit.Motion.ProneSpeed : *pace));
	} else if (IsProne) {
		if (Class->IsCrawling) {
			speed -= speed / 3;
		} else {
			speed += speed / 2;
		}
	}
	return(speed);
}


/// <summary>
/// Handles the infantry discovering that its way is blocked.
/// The locomotion code calls this routine when the infantry cannot proceed along its
/// path, so that the object gets a chance to react to the obstruction.
/// </summary>
void InfantryClass::On_Movement_Blocked(void)
{
	BASECLASS::On_Movement_Blocked();
	if (NavCom != NULL && Distance(NavCom) < CELL_LEPTON_W * 4 && Is_JumpJet()) {
		/// nothing
	}
}


/// <summary>
/// Switches a grounded jumpjet over to walking.
/// This routine is used when the remaining journey is too short to be worth taking off
/// for. A walk locomotor is piggybacked onto the jumpjet one and carries the infantry
/// the rest of the way to its navigation target.
/// </summary>
/// <returns>bool; Was the walk locomotor engaged?</returns>
bool InfantryClass::JumpJet_To_Walk(void)
{
	int path_length = 0;
	if (NavCom != NULL) {
		for (int i = 0; i < CONQUER_PATH_MAX; i++) {
			if (Path[i] == FACING_NONE) break;
			if (Path[i] == FACING_COUNT) break;
			path_length++;
		}
	}
	if (path_length >= 4) return(false);

	if (Is_JumpJet()) {
		IPiggyback * piggy = Piggyback_Of(Locomotion.get());
		if (piggy != NULL && !piggy->Is_Piggybacking()) {
			std::unique_ptr<ILocomotion> walk = Create_Locomotor(ClassID_WalkLocomotion);
			walk->Link_To_Object(this);
			piggy = Piggyback_Of(walk.get());
			if (piggy != NULL) {
				Path[0] = FACING_NONE;
				piggy->Begin_Piggyback(Locomotion);
				Locomotion = std::move(walk);
				Locomotion->Move_To(NavCom->Center_Coord());
				return(true);
			}
		}
	}

	return(false);
}


/// <summary>
/// Sends this infantry berzerk.
/// Use this routine to drive a soldier out of its mind. A berzerk soldier will attack
/// whatever happens to be nearby, with no regard for who owns it.
/// </summary>
void InfantryClass::Berzerk(void)
{
	IsBerzerk = true;
}


/// <summary>
/// Is this infantry flying under jumpjet power?
/// A jumpjet type can have a walk locomotor piggybacked onto it while it is down on
/// the ground, so the type alone is not enough -- the locomotor actually in control
/// is examined as well.
/// </summary>
/// <returns>bool; Is the jumpjet locomotor the one in control?</returns>
bool InfantryClass::Is_JumpJet(void) const
{
	if (!Class->IsJumpJet) {
		return(false);
	}

	ClassID const clsid = Locomotion_Class_ID(Locomotion.get());
	return((clsid == ClassID_JumpjetLocomotion) ? true : false);
}


/// <summary>
/// Should the jumpjet infantry fly in order to reach the destination cell? A soldier in the
/// air flies. One on the ground walks a trip of one cell, and a trip of two or three cells
/// inside the playable area that costs at most 7 to walk (gamemd 0x5221D0); it flies any
/// other trip within its walking zone and any trip out of it. An ion storm keeps it down.
/// </summary>
/// <param name="from">The cell the infantry is starting out from.</param>
/// <param name="to">The cell the infantry wants to reach.</param>
/// <returns>bool; Should the trip be made by air?</returns>
bool InfantryClass::Should_JumpJet_Fly(Cell const & from, Cell const & to)
{
	if (IonStormClass::Is_Ion_Storm_Active()) {
		return(false);
	}

	if (HeightAGL > 0) {
		return(true);
	}

	if (House->Is_Human_Player()) {
		CellClass * startptr = &Map[from];
		if (startptr != NULL && startptr->Is_Near_Tunnel_NW()) {
			return(false);
		}
	}

	if (Map.Is_Same_Cell_Zone(from, to, MZONE_INFANTRY, IsOnBridge, Map[to].IsUnderBridge, false)) {
		if (from == to) {
			return(false);
		}
		int dist = std::max(abs(to.X - from.X), abs(to.Y - from.Y));
		if (dist == 1) {
			return(false);
		}
		if (dist < 4 && Map.In_Local_Radar(from) && Map.In_Local_Radar(to)) {
			return(Search.Test_Cell_Walk(from, to, this, IsOnBridge, Map[to].IsUnderBridge, MZONE_INFANTRY) > 7);
		}
	}

	return(true);
}


/// <summary>
/// Moves the infantry closer to whatever it is attacking.
/// Engineers are the special case here -- they must physically reach the building they
/// have been aimed at, so they are given it as a movement destination rather than
/// merely closing to weapon range.
/// </summary>
void InfantryClass::Approach_Target(void)
{
	// A dug-in soldier holds its ground. A computer's soldier packs up when its target is out of the reach of its deploy weapon (InfantryClass::ApproachTarget, 0x522340).
	if (Is_Deployed()) {
		if (TarCom != NULL && !House->Is_Human_Player() && Class->IsDeployFire && !Is_Area_Fire_Deployer() && Get_Class_Weapon_Data(Class->DeployFireWeapon)->Weapon != NULL && !Is_Close_Enough(TarCom, Class->DeployFireWeapon)) {
			Do_Action(DO_UNDEPLOY, true);
		}
		return;
	}

	if (TarCom) {
		if (!Class->IsEngineer || NavCom == TarCom)	{
			BASECLASS::Approach_Target();
			Deploy_Near_Target();
		}
		else {
			Assign_Destination(TarCom, true);
		}
	}
}


/// <summary>
/// Digs a computer player's soldier with InfantryAutoDeploy (Phobos) in when its deploy weapon reaches the target. The code is at the end of
/// InfantryClass::ApproachTarget (0x522378), which returns before it gets there.
/// </summary>
void InfantryClass::Deploy_Near_Target(void)
{
	if (!Is_Auto_Deploying() || TarCom == NULL || House->Is_Human_Player() || !Class->IsDeployer || !Class->IsDeployFire || Is_Area_Fire_Deployer() || Is_Deployed()) {
		return;
	}
	if (Get_Class_Weapon_Data(Class->DeployFireWeapon)->Weapon == NULL || !Is_Close_Enough(TarCom, Class->DeployFireWeapon)) {
		return;
	}
	if (!Locomotion->Is_Moving()) {
		Do_Action(DO_DEPLOY, true);
		return;
	}
	Locomotion->Stop_Moving();
	ShouldDeploy = true;
	// gamemd draws a number here and does not use it.
	Random_Pick(0, 2);
}


/// <summary>
/// Digs in a soldier that Deploy_Near_Target stopped (InfantryClass::vt_entry_54C, 0x521B40). Without InfantryAutoDeploy the guard code
/// digs the soldier in at its next turn.
/// </summary>
void InfantryClass::Walk_Ended(void)
{
	if (ShouldDeploy && Is_Auto_Deploying()) {
		ShouldDeploy = false;
		Do_Action(DO_DEPLOY, true);
	}
}


bool InfantryClass::Is_Auto_Deploying(void) const
{
	return(Class->Unit.Deploy.IsAutoDeployingInfantry.value_or(Rule->UnitDefault.General.IsAutoDeployingInfantry));
}


/// <summary>
/// Can this infantry repair and capture buildings?
/// </summary>
/// <returns>bool; Is this soldier an engineer?</returns>
bool InfantryClass::Is_Renovator(void) const
{
	return(Class->IsEngineer);
}


/// <summary>
/// Handles the guard mission for this infantry.
/// Attack dogs left standing about on tiberium will turn to face east and then lie
/// down, which is how they come to be found sleeping in the fields. Everything else
/// about guard duty is left to the normal FootClass handler.
/// </summary>
/// <returns>The delay in game frames before this mission should be processed again.</returns>
int InfantryClass::Do_MISSION_GUARD(void)
{
	// The guard helper runs before the normal guard mission, as InfantryClass::Mission_Guard (0x51F620) does.
	int const deploy_delay = Do_Guard_Deploy();
	if (deploy_delay >= 0) {
		return(deploy_delay);
	}

	return(BASECLASS::Do_MISSION_GUARD());
}


/// <summary>
/// Handles the area guard mission for this infantry. The guard helper runs before the normal area guard mission, as
/// InfantryClass::Mission_AreaGuard (0x51F640) does, so a computer's Deployer soldier digs in from this mission too.
/// </summary>
/// <returns>The delay in game frames before this mission should be processed again.</returns>
int InfantryClass::Do_MISSION_GUARD_AREA(void)
{
	int const deploy_delay = Do_Guard_Deploy();
	if (deploy_delay >= 0) {
		return(deploy_delay);
	}
	return(BASECLASS::Do_MISSION_GUARD_AREA());
}


ClassID InfantryClass::Class_ID(void) const
{
	return(ClassID_InfantryClass);
}


/// <summary>
/// Fetches the RTTI type of this object.
/// </summary>
/// <returns>Returns with RTTI_INFANTRY.</returns>
RTTIType InfantryClass::Fetch_RTTI(void) const
{
	return(RTTI_INFANTRY);
}


/// <summary>
/// Handles a player click on a map cell while this infantry is selected.
/// This routine defers to the FootClass handler; infantry have no cell click
/// behavior of their own beyond the normal movement and attack orders.
/// </summary>
/// <returns>bool; Was the click acted upon?</returns>
bool InfantryClass::Active_Click_With(ActionType action, Cell const & cell, bool is_waypoint)
{
	return(BASECLASS::Active_Click_With(action, cell, is_waypoint));
}


/// <summary>
/// The Iron Curtain kills infantry outright (InfantryClass::IronCurtain, 0x522600), and the house
/// that raised the curtain gets the credit.
/// </summary>
void InfantryClass::Iron_Curtain(int duration, HouseClass * house, bool force_shield)
{
	if (Is_Immune_To_Iron_Curtain(force_shield)) {
		return;
	}
	switch (Curtain_Effect(*Class, force_shield)) {
		case CURTAIN_PASSES:
			return;
		case CURTAIN_PROTECTS:
			BASECLASS::Iron_Curtain(duration, house, force_shield);
			return;
		default:
			break;
	}
	int damage = Class->MaxStrength;
	Take_Damage(damage, 0, Curtain_Warhead(*Class, force_shield), NULL, true, false, house);
}


/// <summary>
/// Digs a Deployer soldier in or packs it up on the guard mission, as the guard helper of
/// InfantryClass::Mission_Guard does (FUN_00521320, 0x521320). A dug-in soldier with an
/// UndeployDelay of zero or more packs up when the delay ends. One with a negative UndeployDelay
/// keeps a target in range while dug in, and a computer's soldier digs in on its own.
/// </summary>
/// <returns>The delay in game frames before the guard mission runs again, or -1 when the normal guard mission should run.</returns>
int InfantryClass::Do_Guard_Deploy(void)
{
	if (!Class->IsDeployer) {
		return(-1);
	}

	if (Is_Deployed()) {
		if (Class->UndeployDelay >= 0) {
			Do_Action(DO_UNDEPLOY, true);
			return(Class->DoControls[DO_UNDEPLOY].Count);
		}

		if (!Class->IsDeployFire) {
			return(-1);
		}

		// A radiation-immune deployer, such as the Desolator, fires at its own cell only while the radiation
		// centered there has fallen below a third of its deploy weapon's RadLevel (0x521320, immune branch).
		// Otherwise it waits a random 10 to 20 frames and checks again.
		if (Class->IsImmuneToRadiation) {
			WeaponTypeClass const * weapon = Get_Class_Weapon_Data(Class->DeployFireWeapon)->Weapon;
			int const threshold = weapon != NULL ? weapon->RadLevel / 3 : 0;
			Cell const cell = Get_Cell();
			int const spread = weapon != NULL && weapon->WarheadPtr != NULL ? (int)weapon->WarheadPtr->CellSpread : 0;
			int const level = RadSiteClass::Level_Centered_On(cell, spread, weapon != NULL ? weapon->RadType : RadiationTypes::GENERAL);
			if (level < 0 || level < threshold) {
				Assign_Target(&Map[cell]);
				if (Can_Fire(TarCom, Class->DeployFireWeapon) == FIRE_OK) {
					Fire_At(TarCom, Class->DeployFireWeapon);
					Assign_Target(NULL);
					Do_Action(DO_DEPLOYED_FIRE);
					return(Class->DoControls[DO_DEPLOYED_FIRE].Count);
				}
				Assign_Target(NULL);
			}
			int const ticks = int(Current_Mission_Control().Rate * TICKS_PER_MINUTE + 0.5);
			return(ticks + Random_Pick(10, 20));
		}
		Refresh_Deployed_Target();
		return(Deploy_Delay());
	}

	// A human's soldier never digs in on its own. A computer's soldier digs in once the AI's frame delay
	// has passed since its mission started, and only when it has no destination and stays in its archive cell.
	if (House->Is_Human_Player() || Class->UndeployDelay >= 0 || !Class->IsDeployFire || Class->IsImmuneToRadiation || NavCom != NULL) {
		return(-1);
	}
	// The advanced computer player tells its soldiers itself when to dig in.
	if (House->Leads_Own_Army() && Team == NULL) {
		return(-1);
	}
	if (Rule->AIAutoDeployFrameDelay.Pick((int)House->Difficulty) + MissionStartFrame >= Frame) {
		return(-1);
	}
	if (ArchiveTarget != NULL && ArchiveTarget->Center_Coord().As_Cell() != Center_Coord().As_Cell()) {
		return(-1);
	}

	if (!Locomotion->Is_Moving()) {
		Do_Action(DO_DEPLOY, true);
		return(Class->DoControls[DO_DEPLOY].Count);
	}

	// The soldier stops first. ShouldDeploy marks it to dig in once it has stopped (InfantryClass::vt_entry_54C, 0x521B40).
	Locomotion->Stop_Moving();
	ShouldDeploy = true;
	return(Deploy_Delay());
}


/// <summary>
/// Keeps a dug-in soldier's target while its deploy weapon reaches it with a clear line. Otherwise the soldier takes
/// the greatest threat within range, or no target if there is none (InfantryClass::vt_entry_428, 0x51F330).
/// </summary>
void InfantryClass::Refresh_Deployed_Target(void)
{
	int const which = What_Weapon_Should_I_Use(NULL);
	if (TarCom != NULL && Is_Close_Enough(TarCom, which)) {
		return;
	}

	AbstractClass * target = Greatest_Threat(THREAT_RANGE, Center_Coord(), false);
	if (TarCom != NULL || target != NULL) {
		Assign_Target(target);
		if (target != NULL) {
			return;
		}
	}

	// With nothing to shoot, a soldier that is not on Guard goes back to idle, unless it is a jumpjet (vt_entry_428, 0x51F330).
	if (CurrentMission != MISSION_GUARD && !Class->IsJumpJet) {
		Enter_Idle_Mode(false, true);
	}
}


/// <summary>
/// The frames until the guard mission checks a digging-in or dug-in soldier again: the current mission's
/// rate in ticks, rounded, plus up to two frames at random (InfantryClass::Mission_Guard, 0x51F620).
/// </summary>
int InfantryClass::Deploy_Delay(void) const
{
	int const ticks = int(Current_Mission_Control().Rate * TICKS_PER_MINUTE + 0.5);
	return(ticks + Random_Pick(0, 2));
}


/// <summary>
/// Does this soldier deploy to fire, with an AreaFire weapon in its DeployFireWeapon slot?
/// </summary>
bool InfantryClass::Is_Area_Fire_Deployer(void) const
{
	if (!Class->IsDeployer || !Class->IsDeployFire) {
		return(false);
	}
	WeaponTypeClass const * weapon = Get_Class_Weapon_Data(Class->DeployFireWeapon)->Weapon;
	return(weapon != NULL && weapon->IsAreaFire);
}
