/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "jumpjet.h"

#include "_map.h"
#include "_rules.h"
#include "building.h"
#include "cell.h"
#include "computerai.h"
#include "dbgprint.h"
#include "envswitch.h"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "infantry.h"
#include "infatype.h"
#include "inline.h"
#include "ion.h"
#include "mouse.h"
#include "phobosdraw.h"
#include "phobosdrawrules.h"
#include "rules.h"
#include "unit.h"
#include "unitservice.h"
#include "unittype.h"
#include "saveload.h"
#include "savestream.h"

#include "layer.hh"
#include "simmath.h"
#include "warhead.h"

#include <algorithm>
#include <vector>


/// <summary>
/// Creates a jumpjet locomotor.
/// The unit starts out sitting on the ground with no destination, turning at the rate the
/// rules call for.
/// </summary>
JumpjetLocomotionClass::JumpjetLocomotionClass(void) :
	BASECLASS(),
	HeadToCoord(COORD_NONE),
	IsMoving(false),
	CurrentState(GROUNDED),
	Facing(Rule->JumpjetTurnRate),
	CurrentSpeed(0.0),
	TargetSpeed(0.0),
	CrashSpeed(0.0),
	FlightLevel(0),
	CurrentWobble(0.0),
	IsLanding(false)
{
	All_Jumpjets().push_back(this);
}


/// <summary>
/// Destroys the jumpjet locomotor.
/// </summary>
JumpjetLocomotionClass::~JumpjetLocomotionClass(void)
{
	std::vector<JumpjetLocomotionClass const *> & all = All_Jumpjets();
	std::vector<JumpjetLocomotionClass const *>::iterator const found = std::find(all.begin(), all.end(), this);
	if (found != all.end()) {
		*found = all.back();
		all.pop_back();
	}
}


/// <summary>
/// Every jumpjet locomotor that exists, in no order that means anything. The list is never destroyed, so a
/// locomotor that outlives the other statics at exit can still leave it.
/// </summary>
std::vector<JumpjetLocomotionClass const *> & JumpjetLocomotionClass::All_Jumpjets(void)
{
	static std::vector<JumpjetLocomotionClass const *> * const all = new std::vector<JumpjetLocomotionClass const *>;
	return(*all);
}


// The flight figures of the vehicle: those of the warhead that lifted it, which are Phobos keys, or those of its type.
int JumpjetLocomotionClass::Turn_Rate(void) const
{
	return(Lifter != NULL ? Lifter->Hold.JumpjetTurnRate.value_or(LinkedTo->TClass->JumpjetTurnRate) : LinkedTo->TClass->JumpjetTurnRate);
}


int JumpjetLocomotionClass::Cruise_Speed(void) const
{
	return(Lifter != NULL ? Lifter->Hold.JumpjetSpeed.value_or(LinkedTo->TClass->JumpjetSpeed) : LinkedTo->TClass->JumpjetSpeed);
}


double JumpjetLocomotionClass::Climb_Step(void) const
{
	return(Lifter != NULL ? Lifter->Hold.JumpjetClimb.value_or(LinkedTo->TClass->JumpjetClimb) : LinkedTo->TClass->JumpjetClimb);
}


double JumpjetLocomotionClass::Crash_Step(void) const
{
	return(Lifter != NULL ? Lifter->Hold.JumpjetCrash.value_or(LinkedTo->TClass->JumpjetCrash) : LinkedTo->TClass->JumpjetCrash);
}


int JumpjetLocomotionClass::Cruise_Height(void) const
{
	return(Lifter != NULL ? Lifter->Hold.JumpjetHeight.value_or(LinkedTo->TClass->JumpjetHeight) : LinkedTo->TClass->JumpjetHeight);
}


double JumpjetLocomotionClass::Acceleration(void) const
{
	return(Lifter != NULL ? Lifter->Hold.JumpjetAccel.value_or(LinkedTo->TClass->JumpjetAccel) : LinkedTo->TClass->JumpjetAccel);
}


double JumpjetLocomotionClass::Wobble_Rate(void) const
{
	return(Lifter != NULL ? Lifter->Hold.JumpjetWobbles.value_or(LinkedTo->TClass->JumpjetWobbles) : LinkedTo->TClass->JumpjetWobbles);
}


int JumpjetLocomotionClass::Wobble_Height(void) const
{
	bool const still = Lifter != NULL ? Lifter->Hold.IsJumpjetNoWobbles.value_or(LinkedTo->TClass->IsJumpjetNoWobbles) : LinkedTo->TClass->IsJumpjetNoWobbles;
	if (still) {
		return(0);
	}
	return(Lifter != NULL ? Lifter->Hold.JumpjetDeviation.value_or(LinkedTo->TClass->JumpjetDeviation) : LinkedTo->TClass->JumpjetDeviation);
}


/// <summary>
/// Attaches the jumpjet locomotor to the object it drives and restarts its facing tracker at
/// DIR_E, at the rate of turn the unit's type gives. The tracker starts East rather than north,
/// as gamemd links a jumpjet (JumpjetLocomotionClass::Link_To_Object, 0x54AD30).
/// </summary>
/// <param name="pointer">Pointer to the foot class object this locomotor will carry about.</param>
void JumpjetLocomotionClass::Link_To_Object(void *pointer)
{
	BASECLASS::Link_To_Object(pointer);
	FacingClass face(Turn_Rate());
	face.Set(DIR_E);
	Facing = face;
}


/// <summary>
/// Is the jumpjet under orders to move?
/// This asks whether the unit has a destination, not whether it happens to be in the air.
/// </summary>
/// <returns>bool; Does the jumpjet have somewhere to be?</returns>
bool JumpjetLocomotionClass::Is_Moving(void)
{
	return(IsMoving);
}


/// <summary>
/// Fetches the destination the jumpjet has been ordered to.
/// </summary>
/// <returns>Returns with the destination coordinate. Otherwise, COORD_NONE is
/// returned.</returns>
Coord JumpjetLocomotionClass::Destination(void)
{
	if (Is_Moving()) {
		return(HeadToCoord);
	} else {
		return(COORD_NONE);
	}
}


/// <summary>
/// Handles the per frame processing of the jumpjet.
/// This is the driver for the flight state machine, called by the owning object's AI. It
/// also looks after the bookkeeping that comes of a unit moving in and out of the shroud,
/// and resubmits the object to the map when its display layer changes. An ion storm will
/// bring down anything caught off the ground.
/// </summary>
bool JumpjetLocomotionClass::Process(void)
{
	Facing.Set_ROT(Turn_Rate());
	LayerType layer = In_Which_Layer();

	if (Is_Moving() || Is_Moving_Now() || (LinkedTo->IsAttackedByLocomotor && CurrentState != HOVERING)) {
		Movement_AI();
		if (!LinkedTo->IsActive) {
			return(false);
		}

		// A jumpjet in the air when an ion storm is up crashes, whatever its type (FootClass::Crash, called at 0x54AF28).
		// gamemd's test for an ion storm (0x53A130) always answers no, and nothing here raises a storm, so this is not reached.
		if (IonStormClass::Is_Ion_Storm_Active()) {
			if (CurrentState != GROUNDED && CurrentState != CRASHING) {
				LinkedTo->Crash(NULL);
				if (!LinkedTo->IsActive || LinkedTo->IsInLimbo) {
					return(false);
				}
			}
		}

		// A vehicle that crashed in the air starts to fall now, keeping its speed and heading. A held vehicle
		// that was let go is already falling (JumpjetLocomotionClass, 0x54AF33).
		if (LinkedTo->IsCrashing && CurrentState != CRASHING && !LinkedTo->IsAttackedByLocomotor && LinkedTo->HeightAGL > 0) {
			Begin_Crash();
		}

		switch (CurrentState) {
			case GROUNDED:
				Process_Grounded();
				break;

			case ASCENDING:
				Process_Ascent();
				break;

			case HOVERING:
				Process_Hover();
				break;

			case CRUISING:
				Process_Cruise();
				break;

			case DESCENDING:
				Process_Descent();
				break;

			case CRASHING:
				Process_Crashing();
				break;
		}

		// A falling vehicle that its landing destroyed has nothing left to process.
		if (!LinkedTo->IsActive) {
			return(false);
		}

		if (LinkedTo->IsSelected && LinkedTo->House != PlayerPtr) {
			if (Map.Is_Shrouded(LinkedTo->PositionCoord) || (Scen->Special.IsFogOfWar && Map.Is_Fogged(LinkedTo->PositionCoord))) {
				LinkedTo->Unselect();
			}
		}

		for (int index = 0; index < Houses.Count(); index++) {
			HouseClass * house = Houses[index];
			if (house != LinkedTo->House && house->Is_Player_View() && !LinkedTo->DiscoveredBy[house] && !Map.Is_Shrouded(LinkedTo->PositionCoord, house)) {
				LinkedTo->Revealed(house);
			}
		}
	}

	// A passenger of an open-topped transport moves in limbo. In a layer it would be drawn, and stay there once it is deleted.
	if (In_Which_Layer() != layer && !LinkedTo->IsInLimbo) {
		Map.Submit(LinkedTo);
	}

	return(false);
}


/// <summary>
/// Assigns a new destination for the jumpjet to fly to.
/// The destination is nudged to a nearby spot the unit can actually settle into, and any
/// landing reservation it was holding is given up. A unit already on its way down will climb
/// back to cruise height to make the trip.
/// </summary>
/// <param name="to">The coordinate to fly to, or COORD_NONE to give the unit no
/// destination at all.</param>
void JumpjetLocomotionClass::Move_To(Coord to)
{
	// A vehicle that is falling after a let go has no destination until it lands (gamemd SetDestination, 0x4D94B0).
	if (LinkedTo->IsCrashing) {
		return;
	}

	if (CurrentState != GROUNDED) {
		Drop_Landing_Claim();
	}

	HeadToCoord = to;

	// A BalloonHover vehicle never lands, so it goes to the destination itself, over a structure if need be. A BalloonHover
	// soldier, such as the Rocketeer, goes to a free spot of a nearby cell as other soldiers do (JumpjetLocomotionClass::Move_To, 0x54B415).
	if (to != COORD_NONE && LinkedTo->RTTI == RTTI_UNIT && LinkedTo->TClass->IsBalloonHover && Map.In_Radar(to.As_Cell())) {
		HeadToCoord = Map[to.As_Cell()].Center_Coord();
		Set_Ref(LinkedTo, LinkedTo->NavCom, &Map[HeadToCoord]);
		IsMoving = true;
		if (CurrentState == DESCENDING) {
			CurrentState = ASCENDING;
			FlightLevel = Cruise_Height();
		}
		return;
	}

	if (to != COORD_NONE) {
		// gamemd searches for the spot with SpeedType Hover and the Fly movement zone whatever the unit's own speed type is (JumpjetLocomotionClass::Move_To, 0x54B2C7 and 0x54B36A).
		// A vehicle that does not hover as a balloon keeps off the cells under a bridge and ignores the bridge flag of its destination;
		// soldiers, aircraft and BalloonHover vehicles allow them and follow the flag (gamemd 0x54B25D to 0x54B36A).
		bool const plain_vehicle = LinkedTo->RTTI == RTTI_UNIT && !LinkedTo->TClass->IsBalloonHover;
		bool const under_bridge = !plain_vehicle && Map[to].IsUnderBridge;
		Cell cell = Map.Nearby_Location(to.As_Cell(), SPEED_HOVER, -1, MZONE_FLYER, under_bridge, Point2D(1, 1), false, false, false, !plain_vehicle);
		Coord free = Closest_Free_Spot(cell);
		if (free != COORD_NONE) {
			HeadToCoord = free;
			// A soldier on its way into a transport or structure keeps that as its destination (0x54B421). gamemd does
			// this for vehicles too, where it also keeps the head-to point; that part is not ported.
			bool const entering = LinkedTo->MissionQueue == MISSION_ENTER || LinkedTo->Get_Mission() == MISSION_ENTER;
			if (LinkedTo->RTTI != RTTI_INFANTRY || !entering) {
				Set_Ref(LinkedTo, LinkedTo->NavCom, &Map[HeadToCoord]);
			}
			IsMoving = true;
			if (CurrentState == DESCENDING) {
				CurrentState = ASCENDING;
				FlightLevel = Cruise_Height();
			}
		}
	} else {
		IsMoving = false;
	}
}


/// <summary>
/// Halts the jumpjet. A unit a locomotor warhead holds stops where it is and hovers. Any other
/// moving unit is sent to the closest spot it could put down in; a BalloonHover unit instead
/// hovers at the middle of the nearby cell it is sent to. A unit with nowhere at all to go is
/// destroyed rather than left hanging in the air.
/// </summary>
void JumpjetLocomotionClass::Stop_Moving(void)
{
	// A vehicle that is falling after a let go keeps falling; it does not hover where it is.
	if (LinkedTo->IsCrashing) {
		return;
	}

	// A unit a locomotor warhead holds stops where it is.
	if (IsMoving && LinkedTo->IsAttackedByLocomotor && CurrentState != GROUNDED) {
		Drop_Landing_Claim();
		CurrentSpeed = 0;
		TargetSpeed = 0;
		HeadToCoord = COORD_NONE;
		IsMoving = false;
		CurrentState = HOVERING;
		return;
	}
	if (IsMoving) {
		if (CurrentState != GROUNDED) {
			Drop_Landing_Claim();
		}
		Cell cell = LinkedTo->PositionCoord.As_Cell();
		Cell nearby = Map.Nearby_Location(cell, LinkedTo->TClass->Speed, -1, LinkedTo->TClass->MZone);
		if (nearby != CELL_NONE) {
			Coord nearby_coord = nearby.As_Coord();
			nearby_coord.Z = Map.Get_Height_GL(nearby_coord);
			if (Map[nearby].IsUnderBridge) {
				nearby_coord.Z += BRIDGE_LEPTON_HEIGHT;
			}
			Move_To(nearby_coord);
		} else {
			// The kill runs the dying unit's Stun, which stops its driver and so comes back here; the move is dropped first so that call does nothing.
			IsMoving = false;
			HeadToCoord = COORD_NONE;
			LinkedTo->Take_Damage(LinkedTo->Strength, 0, Rule->C4Warhead, NULL, true, true);
		}
	}
}


void JumpjetLocomotionClass::Drop_Landing_Claim(void)
{
	if (HeadToCoord != COORD_NONE && IsLanding) {
		LinkedTo->Clear_Occupy_Bit(HeadToCoord);
		IsLanding = false;
	}
}


/// <summary>
/// Drops a vehicle that a locomotor warhead let go in the air straight down to the ground under
/// it. The fall never cruises or climbs, and it does not wait for a free landing spot: whatever
/// is under the vehicle is crushed when it lands (JumpjetLocomotionClass, 0x54C550).
/// </summary>
void JumpjetLocomotionClass::Begin_Fall(void)
{
	if (CurrentState == GROUNDED) {
		return;
	}

	Drop_Landing_Claim();

	CurrentSpeed = 0;
	TargetSpeed = 0;
	CrashSpeed = Crash_Step();

	// A held vehicle first drifts to the centre of its cell, then falls (JumpjetLocomotionClass, 0x54AF33).
	Coord const here = LinkedTo->PositionCoord;
	Coord const centre = Map[here].Center_Coord();
	if (LinkedTo->IsAttackedByLocomotor && Point2D(centre) != Point2D(here)) {
		HeadToCoord = Coord(centre.X, centre.Y, here.Z);
		IsMoving = true;
		CurrentState = CRUISING;
	} else {
		HeadToCoord = COORD_NONE;
		IsMoving = false;
		CurrentState = CRASHING;
	}
}


/// <summary>
/// Starts the fall of a vehicle that crashed in the air without being held. Unlike a held
/// vehicle, it keeps flying at its present speed along its heading while it falls and spins
/// (JumpjetLocomotionClass, 0x54AF33).
/// </summary>
void JumpjetLocomotionClass::Begin_Crash(void)
{
	Drop_Landing_Claim();
	CrashSpeed = Crash_Step();
	FlightLevel = -5;
	CurrentState = CRASHING;

	// A soldier starts its air death sequence as it begins to fall (0x54B028).
	if (LinkedTo->RTTI == RTTI_INFANTRY) {
		static_cast<InfantryClass *>(LinkedTo)->Do_Action(DO_AIR_DEATH_START, false);
	}
}


/// <summary>
/// Leans the vehicle forwards by its speed and sideways by its turn (Phobos JumpjetTilt). A leaning vehicle has no cache key.
/// </summary>
Matrix3D JumpjetLocomotionClass::Leaned(Matrix3D matrix, int *key) const
{
	JumpjetLean const lean = Lean();
	if (lean.Forwards == 0 && lean.Sideways == 0) {
		return(matrix);
	}
	double const step = 2.0 * PhobosDrawRules::PI / PhobosDrawRules::LEAN_STEPS;
	matrix.Rotate_X((float)(lean.Sideways * step));
	matrix.Rotate_Y((float)(lean.Forwards * step));
	if (key != NULL) {
		*key = -1;
	}
	return(matrix);
}


JumpjetLean JumpjetLocomotionClass::Lean(void) const
{
	if (CurrentState == GROUNDED || Lifter != NULL) {
		return(JumpjetLean());
	}
	short const turn = (short)(Facing.Desired().As_Int() - Facing.Current().As_Int());
	return(Jumpjet_Lean(*LinkedTo, CurrentSpeed, Acceleration(), turn));
}


Matrix3D JumpjetLocomotionClass::Build_Draw_Matrix(int *key, bool matrix)
{
	return(Leaned(BASECLASS::Build_Draw_Matrix(key, matrix), key));
}


Matrix3D JumpjetLocomotionClass::Build_Shadow_Matrix(int *key, bool matrix)
{
	return(Leaned(BASECLASS::Build_Shadow_Matrix(key, matrix), key));
}


/// <summary>
/// Reports the speed the jumpjet is moving at now.
/// </summary>
/// <returns>double; The current speed, in leptons per game frame.</returns>
double JumpjetLocomotionClass::Current_Speed(void) const
{
	return(CurrentSpeed);
}


/// <summary>
/// Reports the speed the jumpjet is working up to.
/// </summary>
/// <returns>double; The target speed, in leptons per game frame.</returns>
double JumpjetLocomotionClass::Target_Speed(void) const
{
	return(TargetSpeed);
}


/// <summary>
/// Reports the direction the locomotor is tracking. Movement copies it into the unit's primary
/// facing, except while a locomotor warhead holds the unit.
/// </summary>
/// <returns>DirType; The current facing of the locomotor's tracker.</returns>
DirType JumpjetLocomotionClass::Facing_Current(void) const
{
	return(Facing.Current());
}


/// <summary>
/// Names the flight state the jumpjet is in.
/// </summary>
/// <returns>char const *; The name of the ProcessStateType value.</returns>
char const * JumpjetLocomotionClass::State_Name(void) const
{
	switch (CurrentState) {
		case GROUNDED:
			return("GROUNDED");
		case ASCENDING:
			return("ASCENDING");
		case HOVERING:
			return("HOVERING");
		case CRUISING:
			return("CRUISING");
		case DESCENDING:
			return("DESCENDING");
		case CRASHING:
			return("CRASHING");
		case CRASHED:
			return("CRASHED");
	}
	return("INVALID");
}


/// <summary>
/// Sets the facing of the jumpjet.
/// The turn is immediate rather than gradual -- the flight states do their own steering
/// through the locomotor's own facing tracker.
/// </summary>
/// <param name="coord">The direction the unit should be facing.</param>
void JumpjetLocomotionClass::Do_Turn(DirType coord)
{
	LinkedTo->PrimaryFacing.Set(coord);
}


ClassID JumpjetLocomotionClass::Class_ID(void) const
{
	return(ClassID_JumpjetLocomotion);
}


/// <summary>
/// Lists the members this jumpjet locomotor carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void JumpjetLocomotionClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	stream.Serialize(HeadToCoord);
	stream.Serialize(IsMoving);
	stream.Serialize(CurrentState);
	stream.Serialize(Facing);
	stream.Serialize(CurrentSpeed);
	stream.Serialize(TargetSpeed);
	stream.Serialize(FlightLevel);
	stream.Serialize(CurrentWobble);
	stream.Serialize(IsLanding);
	stream.Serialize(CrashSpeed);
	if (stream.Revision() >= PHOBOS_KEYS_REVISION) {
		stream.Serialize(Lifter);
	}

	Piggybacker.Serialize(stream);
}


/// <summary>
/// Does the unit stay in the air with nowhere to go? A BalloonHover type does, and so does a
/// unit a locomotor warhead's holder is lifting.
/// </summary>
bool JumpjetLocomotionClass::Stays_Aloft(void) const
{
	return(LinkedTo->TClass->IsBalloonHover || LinkedTo->IsAttackedByLocomotor);
}


/// <summary>
/// Does the unit hold its altitude where it stops? A unit that deploys to land, such as the
/// Siege Chopper, does, unless it is landing to deploy.
/// </summary>
/// <returns>bool; Should the unit hover at its destination rather than descend?</returns>
bool JumpjetLocomotionClass::Hovers_At_Stop(void) const
{
	if (LinkedTo->RTTI != RTTI_UNIT || LinkedTo->IsAttackedByLocomotor) {
		return(false);
	}
	UnitClass const * unit = static_cast<UnitClass const *>(LinkedTo);
	return(unit->Class->IsSimpleDeployer && unit->Class->IsDeployToLand && !unit->IsLandingToDeploy);
}


/// <summary>
/// Is the unit hovering with no flight left to make? A unit still flying toward its destination is not.
/// </summary>
bool JumpjetLocomotionClass::Is_Stopped_Aloft(void) const
{
	if (LinkedTo->HeightAGL <= 0 || CurrentState != HOVERING) {
		return(false);
	}
	return(!IsMoving || Point2D(HeadToCoord) == Point2D(LinkedTo->PositionCoord));
}


/// <summary>
/// Does the unit stay in the air over the coordinate instead of coming down? A jump jet does over water or beach
/// (JumpjetLocomotionClass, 0x54C550), unless it is entering something or a locomotor warhead holds it. A unit landing
/// to deploy looks for land around it instead.
/// </summary>
bool JumpjetLocomotionClass::Hovers_Over_Water(Coord const & at) const
{
	LandType const land = Map[at].Land_Type();
	if (land != LAND_WATER && land != LAND_BEACH) {
		return(false);
	}
	if (LinkedTo->IsAttackedByLocomotor || LinkedTo->Get_Mission() == MISSION_ENTER || LinkedTo->MissionQueue == MISSION_ENTER) {
		return(false);
	}
	return(LinkedTo->RTTI != RTTI_UNIT || !static_cast<UnitClass const *>(LinkedTo)->IsLandingToDeploy);
}


/// <summary>
/// Gives the speed for a slowed turn: the speed divided by the divisor, but never below one
/// lepton per game frame.
/// </summary>
static double Slowed_Speed(int speed, int divisor)
{
	int slowed = speed / divisor;
	return(slowed < 1 ? 1.0 : slowed);
}


bool JumpjetLocomotionClass::Begin_Piggyback(std::unique_ptr<ILocomotion> & carried)
{
	return(Piggybacker.Begin(carried));
}


/// <summary>
/// Hands the carried locomotor back to the caller. The hold on the vehicle ends with it, so the
/// vehicle is no longer held, let go or credited to its holder (JumpjetLocomotionClass, 0x54DA50).
/// </summary>
std::unique_ptr<ILocomotion> JumpjetLocomotionClass::End_Piggyback(void)
{
	if (Piggybacker.Has_Locomotor()) {
		LinkedTo->IsAttackedByLocomotor = false;
		LinkedTo->IsLetGoByLocomotor = false;
		Set_Ref(LinkedTo, LinkedTo->LetGoBy, NULL);
		LinkedTo->LetGoByHouse = NULL;
	}
	return(Piggybacker.End());
}


/// <summary>
/// The carried locomotor takes back over once the vehicle is no longer held, or has been let go
/// and landed (JumpjetLocomotionClass, 0x54DB00). A vehicle let go in the air stays held until
/// it lands, so its move orders are refused while it falls.
/// </summary>
bool JumpjetLocomotionClass::Is_Ok_To_End(void)
{
	return(Piggybacker.Has_Locomotor() && (!LinkedTo->IsAttackedByLocomotor || LinkedTo->IsLetGoByLocomotor));
}


/// <summary>
/// Determines which display layer the jumpjet belongs to.
/// The layer follows the unit's altitude, so it is checked every game frame and the object
/// is resubmitted to the map whenever the answer changes. A unit passing beneath a bridge is
/// measured from the bridge deck rather than from the ground.
/// </summary>
/// <returns>Returns with the layer this object should be drawn in.</returns>
LayerType JumpjetLocomotionClass::In_Which_Layer(void)
{
	int height = LinkedTo->HeightAGL;
	if (!LinkedTo->IsOnBridge) {
		if (Map[LinkedTo->Get_Coord()].IsUnderBridge && height >= BRIDGE_LEPTON_HEIGHT && !LinkedTo->IsFalling) {
			height -= BRIDGE_LEPTON_HEIGHT;
		}
	}

	if (height == 0) {
		return(LAYER_GROUND);
	} else if (height < Cruise_Height()) {
		return(LAYER_AIR);
	} else {
		return(LAYER_TOP);
	}
}


/// <summary>
/// Handles the grounded flight state.
/// A landed unit that has been given somewhere to go spins up and takes off. An ion storm
/// overhead keeps it pinned to the ground instead.
/// </summary>
void JumpjetLocomotionClass::Process_Grounded(void)
{
	// A unit takes off only with a destination or a locomotor warhead's lift; a BalloonHover unit placed without orders stays on the ground
	// (JumpjetLocomotionClass, 0x54B980).
	if (Is_Moving() || LinkedTo->IsAttackedByLocomotor) {
		LinkedTo->Set_Speed(1.0);
		Facing.Set(LinkedTo->PrimaryFacing.Current());
		CurrentSpeed = 0;
		TargetSpeed = 0;
		FlightLevel = Cruise_Height();
		if (!IonStormClass::Is_Ion_Storm_Active()) {
			CurrentState = ASCENDING;
		}
	}
}


/// <summary>
/// Handles the ascent flight state.
/// The unit climbs toward its flight level, picking up speed and turning toward its
/// destination once it is safely clear of the ground. Reaching the flight level puts it into
/// a hover.
/// </summary>
void JumpjetLocomotionClass::Process_Ascent(void)
{
	int height = LinkedTo->HeightAGL;
	if (!LinkedTo->IsOnBridge) {
		if (Map[LinkedTo->Get_Coord()].IsUnderBridge && height >= BRIDGE_LEPTON_HEIGHT) {
			height -= BRIDGE_LEPTON_HEIGHT;
		}
	}

	// A BalloonHover vehicle, such as the Kirov, climbs half the way straight up before it turns and sets off, any other
	// jumpjet a quarter of it (JumpjetLocomotionClass, 0x54BB92).
	bool const is_balloon = LinkedTo->RTTI == RTTI_UNIT && LinkedTo->TClass->IsBalloonHover;
	int const clear_height = FlightLevel / (is_balloon ? 2 : 4);

	if (height >= FlightLevel) {
		CurrentState = HOVERING;
	} else if (height > clear_height && Is_Moving()) {
		TargetSpeed = Cruise_Speed();
		Facing.Set_Desired(DirType().Direction(LinkedTo->PositionCoord, HeadToCoord));
	}
}


/// <summary>
/// Handles the hover flight state.
/// A hovering unit that has somewhere else to be turns toward it and cruises. One that has
/// arrived and has nothing left to shoot at begins its descent.
/// </summary>
void JumpjetLocomotionClass::Process_Hover(void)
{
	if (Is_Moving()) {
		Coord headto = HeadToCoord;
		Coord position = LinkedTo->PositionCoord;
		if (Point2D(headto) == Point2D(position)) {
			if (Let_Go_At_Arrival()) {
				return;
			}
			if (Relocate_If_Claimed(headto.As_Cell())) {
				return;
			}
			Take_Planned_Order();
			if (Stays_Aloft()) {
				Arrive_Aloft();
			} else if (LinkedTo->TarCom == NULL) {
				if (Hovers_At_Stop()) {
					FlightLevel = Cruise_Height();
					Arrive_Aloft();
				} else if (!Hovers_Over_Water(headto)) {
					CurrentState = DESCENDING;
				}
			}
		} else {
			Facing.Set_Desired(DirType().Direction(LinkedTo->PositionCoord, HeadToCoord));
			CurrentState = CRUISING;
		}
	}
}


/// <summary>
/// Lets go of the vehicle this jumpjet carries once the jumpjet reaches its destination. The holder
/// releases the vehicle, which then falls from there, and the vehicle drops to no flight level.
/// </summary>
/// <returns>bool; Was a held vehicle let go?</returns>
bool JumpjetLocomotionClass::Let_Go_At_Arrival(void)
{
	TechnoClass * holder = LinkedTo->LocomotorSource;
	if (!LinkedTo->IsAttackedByLocomotor || holder == NULL) {
		return(false);
	}
	FlightLevel = 0;
	holder->Release_Locomotor(true);
	return(true);
}


/// <summary>
/// Tells whether another jumpjet holds the cell. A jumpjet holds the cell it is over once it is grounded
/// or hovering with no move in hand. gamemd keeps a per-cell claim (CellClass::TryAssignJumpjet, 0x487D70)
/// that a jumpjet leaves in place when it flies off; this test follows the jumpjets' states instead.
/// </summary>
/// <param name="cell">The cell to test.</param>
/// <returns>bool; Is the cell held by a jumpjet other than this one?</returns>
bool JumpjetLocomotionClass::Cell_Claimed_By_Other(Cell const & cell) const
{
	// Only an object that moves by a jumpjet locomotor can hold a cell, so the locomotors are asked and not every
	// object. The answer is one yes or no, so their order does not matter.
	bool claimed = false;
	for (JumpjetLocomotionClass const * jumpjet : All_Jumpjets()) {
		FootClass const * foot = jumpjet->LinkedTo;
		if (foot != NULL && foot != LinkedTo && foot->Locomotion.get() == jumpjet && jumpjet->Holds_Cell(foot, cell)) {
			claimed = true;
			break;
		}
	}

	static bool const checked = Environment_Is_Set("OPENYR_JUMPJET_CHECK");
	if (checked && claimed != Cell_Claimed_By_Other_Object(cell)) {
		DebugString("JUMPJET CLAIM CHECK DIFFERENCE at %d,%d frame %d\n", cell.X, cell.Y, Frame);
	}
	return(claimed);
}


/// <summary>
/// Cell_Claimed_By_Other by a walk over every object, which OPENYR_JUMPJET_CHECK=1 compares with the walk
/// over the locomotors.
/// </summary>
bool JumpjetLocomotionClass::Cell_Claimed_By_Other_Object(Cell const & cell) const
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		if (techno == NULL || !techno->Is_Foot()) {
			continue;
		}

		FootClass const * foot = static_cast<FootClass const *>(techno);
		if (foot == LinkedTo || foot->Locomotion == NULL) {
			continue;
		}

		JumpjetLocomotionClass const * jumpjet = Locomotor_As<JumpjetLocomotionClass const>(foot->Locomotion.get());
		if (jumpjet != NULL && jumpjet->Holds_Cell(foot, cell)) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Tells whether the object, which moves by this locomotor, holds the cell.
/// </summary>
bool JumpjetLocomotionClass::Holds_Cell(FootClass const * foot, Cell const & cell) const
{
	if (!foot->IsActive || foot->IsInLimbo || (CurrentState != GROUNDED && CurrentState != HOVERING)) {
		return(false);
	}

	// A hovering unit that has reached its destination still counts as moving, so only one with somewhere else to go is passed over.
	if (IsMoving && Point2D(HeadToCoord) != Point2D(foot->PositionCoord)) {
		return(false);
	}

	return(foot->Get_Cell() == cell);
}


/// <summary>
/// Sends the jumpjet to a random neighbouring cell when the cell it has reached is held by another
/// jumpjet, as gamemd does on arrival (JumpjetLocomotionClass, 0x54BA30 and 0x54BFF0). The neighbour
/// is picked with the synchronised random number generator, so every machine picks the same one.
/// A neighbour off the map does not take the unit, which settles on the held cell instead.
/// </summary>
/// <param name="cell">The cell the jumpjet has arrived at.</param>
/// <returns>bool; Was the jumpjet sent on to another cell?</returns>
bool JumpjetLocomotionClass::Relocate_If_Claimed(Cell const & cell)
{
	if (!Cell_Claimed_By_Other(cell)) {
		return(false);
	}

	Cell const neighbour = Adjacent_Cell(cell, (FacingType)Random_Pick(0, 7));
	// Is_Valid does not range check, and a jumpjet at the edge of the map has neighbours off it.
	if (Map.Cell_Slot(neighbour) < 0 || !Map.Is_Valid(neighbour)) {
		return(false);
	}

	Move_To(Map[neighbour].Center_Coord());
	return(true);
}


/// <summary>
/// Has a unit that is over its destination with no target take the next order of its plan on its next update. A unit
/// that hovers there keeps its Move mission and never goes idle, so the locomotor starts the order, as gamemd's does
/// (JumpjetLocomotionClass, 0x54BD30 and 0x54BFF0, calling 0x6385C0).
/// </summary>
void JumpjetLocomotionClass::Take_Planned_Order(void)
{
	if (LinkedTo->TarCom == NULL && LinkedTo->IsPlanRunning) {
		LinkedTo->IsPlanAdvanceDeferred = true;
	}
}


/// <summary>
/// Settles a unit that stays in the air at its destination. The unit keeps its moving flag and its
/// destination and goes on hovering, so its Move mission continues and it takes no target of its own
/// (JumpjetLocomotionClass, 0x54BE62). Then it is given the next waypoint of its path, if it has one.
/// A hovering unit never goes idle, so Enter_Idle_Mode does not do this.
/// A vehicle still linked to the weapons factory it left is released from it.
/// </summary>
void JumpjetLocomotionClass::Arrive_Aloft(void)
{
	// A vehicle that flew out of a weapons factory is released from it on reaching the door cell.
	if (LinkedTo->RTTI == RTTI_UNIT && LinkedTo->IsTethered) {
		static_cast<UnitClass *>(LinkedTo)->Break_Away_From_Contact();
		if (!LinkedTo->IsActive) {
			return;
		}
	}
	LinkedTo->Advance_Waypoint_Path();
}


/// <summary>
/// Handles the cruise flight state.
/// The unit steers toward its destination and throttles back in steps as it closes on it. A
/// unit turned well away from its heading slows to a crawl, so that it swings round onto the
/// destination instead of circling past it. Once there it drops into a descent, or holds a
/// hover instead while it still has something to shoot at or can deploy to land.
/// </summary>
void JumpjetLocomotionClass::Process_Cruise(void)
{
	Coord position = LinkedTo->PositionCoord;
	Facing.Set_Desired(DirType().Direction(position, HeadToCoord));

	int distance = Point2D(position).Gamemd_Distance_To(Point2D(HeadToCoord));
	if (distance < 20) {
		CurrentSpeed = 0;
		TargetSpeed = 0;
		position.X = HeadToCoord.X;
		position.Y = HeadToCoord.Y;
		bool down = LinkedTo->IsDown;
		LinkedTo->IsDown = false;
		LinkedTo->Set_Coord(position);
		LinkedTo->IsDown = down;
		// A vehicle let go in the air falls once it reaches the spot it was flying to.
		if (LinkedTo->IsCrashing) {
			IsMoving = false;
			HeadToCoord = COORD_NONE;
			CurrentState = CRASHING;
			return;
		}
		// A held vehicle is let go on reaching the spot next to its holder, and falls from there (JumpjetLocomotionClass, 0x54C1A9).
		if (Let_Go_At_Arrival()) {
			return;
		}
		// A jump jet that arrives on a cell another jump jet holds moves on (JumpjetLocomotionClass, 0x54BA30).
		if (Relocate_If_Claimed(position.As_Cell())) {
			return;
		}
		Take_Planned_Order();
		// A BalloonHover unit stays in the air at its destination (JumpjetLocomotionClass, 0x54BD30).
		if (LinkedTo->TarCom == NULL && !Stays_Aloft() && !Hovers_At_Stop()) {
			FlightLevel = 0;
			CurrentState = DESCENDING;
		} else {
			CurrentState = HOVERING;
		}
	} else {
		int const speed = Cruise_Speed();
		int const turn_rate = Turn_Rate();
		bool const lowers_flight_level = LinkedTo->TarCom == NULL && !Stays_Aloft();
		// The heading still to be turned through, in 256ths of a circle.
		int const turn = static_cast<int>(Facing.Difference().As_Dir256());

		if (distance < speed) {
			TargetSpeed = speed / 8;
			if (lowers_flight_level) {
				FlightLevel = Cruise_Height() / 2;
			}
		} else if (distance < speed * 2) {
			TargetSpeed = speed / 4;
			if (lowers_flight_level) {
				FlightLevel = Cruise_Height() / 2;
			}
			if (turn_rate < turn) {
				TargetSpeed = Slowed_Speed(speed, 10);
			}
		} else if (turn_rate > 0 && distance < speed * 50 / turn_rate) {
			TargetSpeed = speed / 2;
			if (lowers_flight_level) {
				FlightLevel = distance;
			}
			if (turn_rate * 5 < turn) {
				TargetSpeed = Slowed_Speed(speed, 5);
			}
		} else {
			TargetSpeed = speed;
			FlightLevel = Cruise_Height();
		}
	}

	// A balloon, a unit that deploys to land, and a destination on water or beach keep the cruising height.
	bool const keeps_height = LinkedTo->TClass->IsBalloonHover ||
		(LinkedTo->RTTI == RTTI_UNIT && static_cast<UnitClass const *>(LinkedTo)->Class->IsDeployToLand) ||
		Map[HeadToCoord].Land_Type() == LAND_WATER || Map[HeadToCoord].Land_Type() == LAND_BEACH;
	if (keeps_height) {
		FlightLevel = Cruise_Height();
	}
}


/// <summary>
/// Handles the descent flight state.
/// The unit reserves the cell it is coming down into and settles onto it, becoming an
/// ordinary grounded object once it touches down. A landing spot that has been taken in the
/// meantime makes the unit give up and go looking for somewhere else to put down.
/// </summary>
void JumpjetLocomotionClass::Process_Descent(void)
{
	// A DeployToLand vehicle turns to DeployDir as it comes down (JumpjetLocomotionClass, 0x54C550).
	if (LinkedTo->RTTI == RTTI_UNIT && static_cast<UnitClass const *>(LinkedTo)->Class->IsDeployToLand) {
		UnitClass const * const unit = static_cast<UnitClass const *>(LinkedTo);
		DirType const deploy(unit->Deploy_Facing().value_or(Rule->DeployDir));
		bool const is_any = unit->Class->Unit.Deploy.Facing.value_or(0) < 0;
		if (!is_any && Facing.Current() != deploy) {
			Facing.Set_Desired(deploy);
		}
	}

	CellClass * cellptr = &Map[HeadToCoord];
	MoveType move = LinkedTo->Can_Enter_Cell(cellptr);
	int spot = CellClass::Spot_Index(HeadToCoord);
	bool stop = true;

	// A DeployToLand unit does not come down on water or beach, or the land types of its IsSimpleDeployer.DisallowedLandTypes; its landing is retargeted below.
	bool const deploy_landing = LinkedTo->RTTI == RTTI_UNIT && static_cast<UnitClass *>(LinkedTo)->IsLandingToDeploy;
	bool const refused = deploy_landing && !static_cast<UnitClass *>(LinkedTo)->May_Simple_Deploy(*cellptr, false, true);

	if (Hovers_Over_Water(HeadToCoord)) {
		if (Relocate_If_Claimed(HeadToCoord.As_Cell())) {
			return;
		}
		CurrentState = HOVERING;
		FlightLevel = Cruise_Height();
		return;
	}

	if (!(refused && !IsLanding) &&
		(cellptr->Is_Spot_Free(spot, cellptr->IsUnderBridge) || IsLanding) &&
		(Map[HeadToCoord].IsUnderBridge || move <= MOVE_MOVING_BLOCK && (move != MOVE_MOVING_BLOCK || IsLanding))) {

		if (!IsLanding) {
			IsLanding = true;
			LinkedTo->Set_Occupy_Bit(HeadToCoord);
		}

		FlightLevel = 0;

		int height = LinkedTo->HeightAGL;
		if (!LinkedTo->IsOnBridge) {
			if (Map[LinkedTo->Get_Coord()].IsUnderBridge && height >= BRIDGE_LEPTON_HEIGHT) {
				height -= BRIDGE_LEPTON_HEIGHT;
			}
		}

		// A jump jet about to touch down on a cell another jump jet holds climbs away instead (JumpjetLocomotionClass, 0x54BA30).
		if (height == 0 && Relocate_If_Claimed(HeadToCoord.As_Cell())) {
			return;
		}

		if (height == 0) {
			LinkedTo->Set_Speed(0.0);
			LinkedTo->Mark(MARK_UP);
			LinkedTo->Set_Coord(HeadToCoord);

			if (LinkedTo->PositionCoord.Z > Map.Get_Height_GL(LinkedTo->PositionCoord)) {
				if (Map[LinkedTo->Get_Coord()].IsUnderBridge) {
					LinkedTo->IsOnBridge = true;
				}
			}

			LinkedTo->Mark(MARK_DOWN);
			HeadToCoord = COORD_NONE;
			IsMoving = false;
			LinkedTo->Assign_Destination(NULL);
			LinkedTo->Per_Cell_Process(PCP_END);

			if (LinkedTo != NULL && LinkedTo->IsActive && !LinkedTo->IsInLimbo && !LinkedTo->IsFalling) {
				LinkedTo->Look();
				CurrentState = GROUNDED;
				IsLanding = false;
				if (LinkedTo->RTTI == RTTI_UNIT) {
					static_cast<UnitClass *>(LinkedTo)->IsLandingToDeploy = false;
				}
				// The object picks up a crate on the cell it lands on (JumpjetLocomotionClass, 0x54C9F6).
				Map[LinkedTo->Get_Coord()].Goodie_Check(LinkedTo);
			}
		}
		stop = false;
	}

	// A deploying unit whose landing is blocked or on water tries only the cells around it, and cancels the deploy when none fits.
	if (stop && deploy_landing) {
		UnitClass * unit = static_cast<UnitClass *>(LinkedTo);
		Cell const landing = unit->Nearby_Landing_Cell();
		if (landing != CELL_NONE) {
			Move_To(Map[landing].Center_Coord());
		} else {
			unit->IsLandingToDeploy = false;
			unit->Assign_Mission(MISSION_GUARD);
			Cancel_Landing();
		}
		return;
	}

	if (stop) Stop_Moving();
}


/// <summary>
/// Gives up a landing and hovers where the unit is.
/// </summary>
void JumpjetLocomotionClass::Cancel_Landing(void)
{
	if (IsLanding) {
		LinkedTo->Clear_Occupy_Bit(HeadToCoord);
		IsLanding = false;
	}
	LinkedTo->Assign_Destination(NULL);
	HeadToCoord = COORD_NONE;
	IsMoving = false;
	CurrentSpeed = 0;
	TargetSpeed = 0;
	CurrentState = HOVERING;
}


/// <summary>
/// Handles the crashing flight state.
/// A vehicle let go in the air drops straight down, by its crash speed each frame; a held vehicle's
/// crash speed grows by one lepton a frame. On touching down it crushes what is under it and becomes
/// an ordinary grounded object.
/// </summary>
void JumpjetLocomotionClass::Process_Crashing(void)
{
	// The fall is truncated to whole leptons (JumpjetLocomotionClass, 0x54CAD2).
	int const top = LinkedTo->PositionCoord.Z;
	Coord fallen = LinkedTo->PositionCoord;
	fallen.Z = static_cast<int>(fallen.Z - CrashSpeed);
	if (LinkedTo->IsAttackedByLocomotor) {
		CrashSpeed += 1.0;
	} else if (LinkedTo->TClass->Unit.Service.IsSpinningInCrash.value_or(Rule->UnitDefault.Jumpjet.IsSpinningInCrash)) {
		// A vehicle that crashed on its own keeps turning on the spot, 45 units of a 256 circle each frame (0x54CB35).
		Facing.Set_Desired(Facing.Current() + DirType(0x2d00));
	}
	LinkedTo->Set_Coord(fallen);

	// A fall that passes down through the height of a bridge deck ends on the deck, and any other fall
	// ends on the ground (JumpjetLocomotionClass, 0x54CA90).
	bool on_deck = false;
	if (Map[LinkedTo->Get_Coord()].IsUnderBridge) {
		int const deck = Map.Get_Height_GL(LinkedTo->PositionCoord) + BRIDGE_LEPTON_HEIGHT;
		on_deck = top >= deck && deck > LinkedTo->PositionCoord.Z;
	}
	if (!on_deck && LinkedTo->HeightAGL > 0) {
		return;
	}

	Coord landed = LinkedTo->PositionCoord;
	landed.Z = Map.Get_Height_GL(landed) + (on_deck ? BRIDGE_LEPTON_HEIGHT : 0);

	// A vehicle that crashed on its own, rather than being let go by a locomotor warhead, ends where it lands:
	// it explodes and is removed, and crushes nothing (JumpjetLocomotionClass, 0x54D019, and notice 0x117C).
	// A soldier plays its last air death sequence there, and stays on the ground until the sequence ends.
	if (!LinkedTo->IsAttackedByLocomotor && LinkedTo->LetGoBy == NULL && LinkedTo->LetGoByHouse == NULL) {
		if (LinkedTo->RTTI == RTTI_UNIT) {
			LinkedTo->Set_Coord(landed);
			IsLanding = false;
			static_cast<UnitClass *>(LinkedTo)->Land_Crashed();
			return;
		}
		if (LinkedTo->RTTI == RTTI_INFANTRY) {
			LinkedTo->Set_Coord(landed);
			IsLanding = false;
			CurrentSpeed = 0;
			TargetSpeed = 0;
			FlightLevel = 0;
			HeadToCoord = COORD_NONE;
			IsMoving = false;
			CurrentState = CRASHED;
			static_cast<InfantryClass *>(LinkedTo)->Land_Crashed();
			return;
		}
	}
	LinkedTo->Set_Speed(0.0);
	LinkedTo->Mark(MARK_UP);
	LinkedTo->IsOnBridge = on_deck;
	LinkedTo->Set_Coord(landed);
	HeadToCoord = COORD_NONE;
	IsMoving = false;
	FlightLevel = 0;

	// The vehicle is off its cell while the landing is checked, so it does not block itself.
	bool blocked = LinkedTo->Crush_On_Landing();
	bool sinks = false;
	if (!blocked && LinkedTo->Can_Enter_Cell(&Map[landed]) != MOVE_OK) {
		bool const land_unit_on_water = LinkedTo->RTTI == RTTI_UNIT && !static_cast<UnitClass *>(LinkedTo)->Class->IsNaval
			&& Map[landed].Land_Type() == LAND_WATER && !Map[landed].IsUnderBridge;
		if (land_unit_on_water) {
			sinks = true;
		} else {
			blocked = true;
		}
	}
	LinkedTo->Mark(MARK_DOWN);
	if (blocked) {
		LinkedTo->Explode_On_Landing();
		return;
	}

	if (sinks) {
		UnitClass * unit = static_cast<UnitClass *>(LinkedTo);
		unit->IsSinking = true;
		// The kill is recorded here, so the completed sinking must not record it again (IsSinkingWreck).
		unit->IsSinkingWreck = true;
		LinkedTo->Credit_Let_Go_Kill(unit, false);
		unit->Stun();
	}

	LinkedTo->Assign_Destination(NULL);
	LinkedTo->Per_Cell_Process(PCP_END);
	LinkedTo->IsCrashing = false;
	LinkedTo->IsLetGoByLocomotor = true;

	if (LinkedTo != NULL && LinkedTo->IsActive && !LinkedTo->IsInLimbo && !LinkedTo->IsFalling) {
		LinkedTo->Look();
		CurrentState = GROUNDED;
		IsLanding = false;
	}
}


/// <summary>
/// Is the jumpjet under way at this instant?
/// A grounded or hovering unit is holding station. Anything else is in transit, whether or
/// not it has been given a destination.
/// </summary>
/// <returns>bool; Is the jumpjet in flight toward somewhere?</returns>
bool JumpjetLocomotionClass::Is_Moving_Now(void)
{
	if (CurrentState != GROUNDED && CurrentState != HOVERING) {
		return(true);
	}
	return(false);
}


/// <summary>
/// Handles the actual flying of the jumpjet.
/// This routine brings the unit up to its target speed, trims its altitude to suit the
/// terrain it is crossing, and then slides it along its current facing. Anything cloaked
/// underneath is made to shimmer as the unit passes over, and a firestorm wall is told when
/// it has been crossed.
/// </summary>
void JumpjetLocomotionClass::Movement_AI(void)
{
	// A passenger that hovered in an open-topped transport still hovers when it is put on the ground, where its cell lists it.
	bool need_to_mark = (CurrentState != HOVERING && CurrentState != CRUISING) || (LinkedTo->IsDown && In_Which_Layer() == LAYER_GROUND);
	bool was_down = LinkedTo->IsDown;

	if (need_to_mark) {
		LinkedTo->Mark(MARK_UP);
	} else {
		LinkedTo->IsDown = false;
	}

	if (TargetSpeed > CurrentSpeed) {
		CurrentSpeed += Acceleration();
		CurrentSpeed = std::min<double>(CurrentSpeed, Cruise_Speed());
	}
	if (TargetSpeed < CurrentSpeed) {
		CurrentSpeed -= Acceleration() * 1.5;
		CurrentSpeed = std::max(CurrentSpeed, 0.0);
	}

	LinkedTo->Set_Speed(CurrentSpeed / Cruise_Speed());

	bool at_destination = LinkedTo->Get_Cell() == HeadToCoord.As_Cell();

	if (CurrentState == HOVERING || CurrentState == CRUISING) {
		CurrentWobble += DEG_TO_RAD(360) / (15.0 / Wobble_Rate());
	} else {
		CurrentWobble = 0;
	}

	int desired_height = Sim_Sin(CurrentWobble) * Wobble_Height() + FlightLevel;
	int height = LinkedTo->Height;
	int ground_height = Map.Get_Height_GL(LinkedTo->PositionCoord);

	// A bridge deck becomes the ground once the unit is within its JumpjetCrash clearance of the deck.
	if (Map[LinkedTo->Get_Coord()].IsUnderBridge && static_cast<double>(ground_height + BRIDGE_LEPTON_HEIGHT) - Crash_Step() <= LinkedTo->PositionCoord.Z) {
		ground_height += BRIDGE_LEPTON_HEIGHT;
	}

	// A balloon keeps measuring its height against the ground and structures below it at its destination.
	int height_diff = 0;
	if (CurrentState != DESCENDING && CurrentState != GROUNDED && (!at_destination || LinkedTo->TClass->IsBalloonHover)) {
		height_diff = height - Desired_Flight_Level();
	} else {
		height_diff = height - ground_height;
	}

	// A crashing vehicle's height is set by Process_Crashing, not by the flight level.
	bool moved = false;
	if (CurrentState != CRASHING && CurrentState != CRASHED && height_diff < desired_height) {
		int height_agl = LinkedTo->HeightAGL;
		if ((Map[LinkedTo->Get_Coord()].IsUnderBridge) && !LinkedTo->IsOnBridge) {
			if (LinkedTo->PositionCoord.Z >= Map.Get_Height_GL(LinkedTo->PositionCoord) + BRIDGE_LEPTON_HEIGHT) {
				height_agl -= BRIDGE_LEPTON_HEIGHT;
			}
		}
		if (height_agl == 0) {
			LinkedTo->Clear_Occupy_Bit(LinkedTo->PositionCoord);
			LinkedTo->IsOnBridge = false;
		}
		// A climb moves one JumpjetClimb step, or the rest of the way when less than a step is left.
		if (desired_height < height_diff + Climb_Step()) {
			height += desired_height - height_diff;
		} else {
			height = static_cast<int>(height + Climb_Step());
		}
		moved = true;
	}
	if (CurrentState != CRASHING && CurrentState != CRASHED && height_diff > desired_height) {
		// A descent moves one JumpjetClimb step, or the rest of the way when less than a step is left.
		if (desired_height <= height_diff - Climb_Step()) {
			height = static_cast<int>(height - Climb_Step());
		} else {
			height += desired_height - height_diff;
		}
		if (height <= ground_height) {
			height = ground_height;
		}
		moved = true;
		height_diff = std::max(height_diff, 0);
	}

	// A unit too low for its wanted height stops dead until it has climbed, except on its destination cell.
	bool is_way_clear = Rule->UnitDefault.General.IsClimbWithoutStop;
	if (!is_way_clear && Rule->UnitDefault.General.IsClimbPredicted) {
		Predicted_Flight_Level(is_way_clear);
	}
	if (LinkedTo->Get_Cell() != HeadToCoord.As_Cell() && !is_way_clear) {
		if (height_diff < desired_height / 2 || height_diff < desired_height / 4) {
			CurrentSpeed = 0;
		}
	}

	if (moved) {
		LinkedTo->Height = height;
		if (need_to_mark) {
			LinkedTo->Mark(MARK_UP);
		}
	}

	Coord new_coord = Move_Coord(LinkedTo->PositionCoord, Facing.Current(), CurrentSpeed);
	LinkedTo->Set_Coord(new_coord);

	if (LinkedTo != NULL) {
		const int & rad = Rule->JumpjetCloakDetectionRadius;
		for (int x = -rad; x <= rad; x++) {
			for (int y = -rad; y <= rad; y++) {
				CellClass * cellptr = &Map[Cell(x, y) + Cell(new_coord)];
				if (cellptr != NULL) {
					ObjectClass * occupier = cellptr->Cell_Occupier(false);
					while (occupier != NULL) {
						TechnoClass * tech = occupier->As_TechnoClass();
						if (tech != NULL) {
							tech->Do_Shimmer();
						}
						occupier = occupier->Next;
					}
					occupier = cellptr->Cell_Occupier(true);
					while (occupier != NULL) {
						TechnoClass * tech = occupier->As_TechnoClass();
						if (tech != NULL) {
							tech->Do_Shimmer();
						}
						occupier = occupier->Next;
					}
				}
			}
		}
	}

	CellClass * cellptr = &Map[new_coord];
	BuildingClass * building = cellptr->Cell_Building();
	if (building && building->Class->IsFirestormWall && building->House->FirestormDefenseActivated) {
		building->Crossing_Firestorm(LinkedTo, true);
	}

	// A held vehicle keeps its body facing while its locomotor heads for the holder (JumpjetLocomotionClass, 0x54D610).
	// A hovering JumpJetTurn soldier turns toward its target instead of toward its heading.
	if (!LinkedTo->IsAttackedByLocomotor) {
		InfantryClass const * soldier = (LinkedTo->RTTI == RTTI_INFANTRY) ? static_cast<InfantryClass const *>(LinkedTo) : NULL;
		if (soldier != NULL && soldier->Class->IsJumpJetTurn && CurrentState == HOVERING && LinkedTo->TarCom != NULL) {
			LinkedTo->PrimaryFacing.Set(LinkedTo->Direction(LinkedTo->TarCom));
		} else {
			LinkedTo->PrimaryFacing.Set(Facing.Current());
		}
	}

	if (need_to_mark) {
		LinkedTo->Mark(MARK_DOWN);
	} else {
		LinkedTo->IsDown = was_down;
	}
}


/// <summary>
/// Finds the closest free spot to the coordinate specified.
/// This is the jumpjet's flavor of the map query -- the spot it returns is raised to ground
/// level, or to bridge level when the cell lies under a bridge, so that it can be landed on.
/// </summary>
/// <param name="to">The coordinate to search near.</param>
/// <returns>Returns with the free coordinate found. Otherwise, COORD_NONE is
/// returned.</returns>
Coord JumpjetLocomotionClass::Closest_Free_Spot(Coord const & to) const
{
	Coord closest = Map.Closest_Free_Spot(to);
	if (closest != COORD_NONE) {
		closest.Z = Map.Get_Height_GL(closest);
		if (Map[closest].IsUnderBridge) {
			closest.Z += BRIDGE_LEPTON_HEIGHT;
		}
	}
	return(closest);
}


/// <summary>
/// Determines the height the jumpjet should be flying at.
/// This routine keeps the unit clear of whatever it is passing over. It looks ahead to the
/// cell being moved into as well, so that the unit climbs before it arrives rather than
/// after.
/// </summary>
/// <returns>Returns with the height, in leptons, that the terrain below demands.</returns>
int JumpjetLocomotionClass::Desired_Flight_Level(void) const
{
	if (Rule->UnitDefault.General.IsClimbPredicted) {
		bool is_way_clear;
		return(Predicted_Flight_Level(is_way_clear));
	}

	Coord coord = LinkedTo->PositionCoord;
	if (Ignores_Buildings_In_Climb(*LinkedTo->TClass)) {
		return(Map.Get_Height_GL(coord));
	}

	int height = Map[coord].Occupier_Height();
	if (Map[coord].IsUnderBridge) {
		height += BRIDGE_LEPTON_HEIGHT;
	}

	if (CurrentSpeed > 0) {
		coord = Adjacent_Cell(coord, (FacingType)Facing.Current().As_Dir8());
		int adjacent_height = Map[coord].Occupier_Height();
		if (Map[coord].IsUnderBridge) {
			height += BRIDGE_LEPTON_HEIGHT;
		}
		if (adjacent_height > height) {
			return(adjacent_height);
		}
		return((height + adjacent_height) / 2);
	}
	return(height);
}


/// <summary>
/// Handles the occupation bits held by the jumpjet.
/// A descending unit reserves the cell it intends to touch down on, and this routine is how
/// that reservation is given up when the object is lifted off the map.
/// </summary>
/// <param name="mark">The marking operation being performed, such as MARK_UP.</param>
void JumpjetLocomotionClass::Mark_All_Occupation_Bits(int mark)
{
	if (mark == MARK_UP) {
		Coord headto = Head_To_Coord();
		if (headto != COORD_NONE && (CurrentState == GROUNDED || IsLanding)) {
			LinkedTo->Clear_Occupy_Bit(headto);
			IsLanding = false;
		}
	}
}


/// <summary>
/// Fetches the coordinate this jumpjet is heading toward.
/// A unit sitting on the ground has nowhere to be, so its own position stands in for the
/// destination.
/// </summary>
/// <returns>Returns with the coordinate being flown to.</returns>
Coord JumpjetLocomotionClass::Head_To_Coord(void)
{
	if (CurrentState == GROUNDED) {
		return(LinkedTo->PositionCoord);
	} else {
		return(HeadToCoord);
	}
}
