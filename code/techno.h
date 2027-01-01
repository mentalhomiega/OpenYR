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

/* $Header: /CounterStrike/TECHNO.H 1     3/03/97 10:25a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : TECHNO.H                                                     *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : April 14, 1994                                               *
 *                                                                                             *
 *                  Last Update : April 14, 1994   [JLB]                                       *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

struct PhobosTechnoState;

// An attack-move order is armed by the AttackMove command and used by the next left release on the map. A
// ground order is an attack-move while the release uses it, while the attack-move key is held, or while Ctrl and Shift are held.
extern bool AttackMoveArmed;
extern bool AttackMoveOrdering;
bool Attack_Move_Key_Held(void);
bool Attack_Move_Pending(void);
bool All_Selected_Can_Attack_Move(void);

#include "_rtti.h"
#include "_voxel.h"
#include "audio/audiohandle.h"
#include "attacheffect.h"
#include "boxed.h"
#include "capture.h"
#include "disklaser.h"
#include "slaveman.h"
#include "spawnman.h"
#include "parasite.h"
#include "temporal.h"
#include "cargo.h"
#include "door.h"
#include "facing.h"
#include "firingstate.h"
#include "flasher.h"
#include "ftimer.h"
#include "globals.h"
#include "house.h"
#include "matrix3d.h"
#include "point.h"
#include "radio.h"
#include "shield.h"
#include "stage.h"
#include "stbuffer.h"
#include "storage.h"
#include "techtype.h" /// This class uses TechnoTypeClass members inline, so the full definition is needed.
#include "timer.h"
#include "veteran.h"

#include "cloak.hh"
#include "detected.hh"
#include "draw.hh"
#include "fire.hh"
#include "infantry.hh"
#include "particle.hh"
#include "talk.hh"
#include "threat.hh"
#include "zgrad.hh"

#include <cstdint>
#include <optional>


class ColorScheme;
class ConvertClass;
class ParticleSystemClass;
class WaveClass;
class WeaponTypeClass;
class ShapeSet;
struct InsigniaPicture;
struct WeaponDataStruct;

/*
 * The recoil of one part of a techno's turret, the turret body or the barrel. The part slides
 * back while it compresses, stays back while it holds, and returns while it recovers. The state
 * is not saved, so a save taken mid-recoil loads with the part at rest.
 */
struct TechnoRecoilState {
	enum Phase {
		PHASE_IDLE,
		PHASE_COMPRESSING,
		PHASE_HOLDING,
		PHASE_RECOVERING
	};

	TechnoRecoilState(void) : CurrentPhase(PHASE_IDLE), FramesLeft(0), TravelPerFrame(0.0f), TravelSoFar(0.0f) {}

	void Fire(TechnoTypeClass::RecoilControlType const & control);
	void Update(TechnoTypeClass::RecoilControlType const & control);

	template<typename S>
	void Serialize(S & stream)
	{
		stream.Serialize(CurrentPhase);
		stream.Serialize(FramesLeft);
		stream.Serialize(TravelPerFrame);
		stream.Serialize(TravelSoFar);
	}

	Phase CurrentPhase;
	int FramesLeft;
	float TravelPerFrame;

	/*
	 * How far the part is back from its rest position, in leptons along its own axis.
	 */
	float TravelSoFar;
};


/****************************************************************************
**	This is the common data between building and units.
*/
class TechnoClass :	public RadioClass,
					public FlasherClass,
					public StageClass
{
		typedef RadioClass BASECLASS;

	public:
		enum {
			RAILGUN_STEPS = 50,
		};

		/*
		**	This is the house that originally owned this factory. Objects buildable
		**	by this house type will be produced from this factory regardless of who
		**	the current owner is.
		*/
		HousesType ActLike;
		CargoClass Cargo;

		VeterancyClass Veterancy;

		/*
		 * These are this object's own armor and firepower multipliers. They are 1.0 unless a
		 * crate powerup has changed them, and they scale on top of the house's biases of the
		 * same name, so a crated unit is tougher or hits harder than others of its type.
		 */
		double ArmorBias;
		double FirepowerBias;

		/*
		**	Idle animations (if any are supported by the object type) are regulated by
		**	this timer. When the timer expires an idle animation occurs. Then the
		**	timer is reinitialized to some random (bounded) setting.
		*/
		CDTimerClass<FrameTimerClass> IdleTimer;

		/*
		 * This is the countdown that blinks this object on the radar after it takes damage, so
		 * the player can see at a glance where he is being attacked.
		 */
		CDTimerClass<FrameTimerClass> RadarFlashTimer;

		// Counts down the Ares SelfHealing.CombatDelay frames after a damaging hit, during which this object does not self heal.
		CDTimerClass<FrameTimerClass> SelfHealDelayTimer;

		/*
		 * The targeting timer holds back the area scan. It starts at 45 frames, and each area scan
		 * restarts it with GuardAreaTargetingDelay plus a random 0 to 2 frames. Losing a target while
		 * more than 10 frames remain restarts it with a random 4 to 8 frames.
		 */
		CDTimerClass<FrameTimerClass> TargetingTimer;

		/*
		 * Set when the on-the-move scan of a Move, Harvest or Guard mission replaced this object's target
		 * (gamemd's ShouldLoseTargetNow), and when a soldier started to charge its own structure without an
		 * order (gamemd's byte 0x68E). Such a target is dropped at the next scan once the weapon cannot
		 * fire at it or reach it, and at once when the mission becomes one that takes no target. Any
		 * assignment of a target clears it.
		 */
		bool IsOpportunityTarget;

		/*
		 * While the Iron Curtain timer runs, this object takes no damage. The tint stage and
		 * its timer step the object's brightness through the curtain's pulse.
		 */
		CDTimerClass<FrameTimerClass> IronCurtainTimer;
		CDTimerClass<FrameTimerClass> IronTintTimer;
		int IronTintStage;
		bool IsForceShielded;

		// The rank last seen: 0 rookie, 1 veteran, 2 elite, or -1 before the first look.
		int CurrentRank;

		/*
		 * Mind control: the units this object holds when its primary weapon's warhead is
		 * MindControl, the object holding this one, and whether the psychic dominator took
		 * this one for good, which mind control cannot undo.
		 */
		std::optional<CaptureManagerClass> CaptureManager;
		TechnoClass * MindControlledBy;
		bool IsPermaControlled;
		bool Is_Mind_Controlled(void) const {return(MindControlledBy != NULL || IsPermaControlled);}

		// Whether the owner's infantry count includes this soldier. An InfantryAbsorb structure drops it while the soldier is inside.
		bool CountedAsOwnedInfantry;

		/*
		 * A trigger can have a house take over another's whole base. Each structure taken
		 * remembers the house it came from and the house that holds it, until a trigger
		 * gives it back or it changes hands another way.
		 */
		HouseClass * OriginallyOwnedByHouse;
		HouseClass * MindControlledByHouse;

		// The aircraft or missiles a Spawns type carries, and for a spawned object the one that launched it.
		std::optional<SpawnManagerClass> SpawnManager;
		TechnoClass * SpawnOwner;

		// The slaves an Enslaves object keeps, and for a slave the object it works for.
		std::optional<SlaveManagerClass> SlaveManager;
		TechnoClass * SlaveOwner;

		// For a vehicle, the bunker it sits in; for a bunker, the vehicle inside it.
		TechnoClass * BunkerLinkedItem;

		// For a DistributedFire object, the targets its last threat scan accepted with their
		// values, and the targets it has fired at since it last went through them all.
		mutable std::vector<std::pair<TechnoClass *, int>> ThreatCandidates;
		mutable bool IsCollectingThreats;
		std::vector<TechnoClass *> AttackedTargets;
		AbstractClass * Distributed_Target(void);
		AbstractClass * Greatest_Threat_Scan(ThreatType method, Coord const & coord, bool onlyenemy) const;
		void Draw_Spawner_Pips(Point2D const & xy, ShapeSet const * pip_shapes, Rect const & rect) const;
		void Draw_Occupant_Pips(Point2D const & xy, Point2D const & offset, ShapeSet const * pip_shapes, Rect const & rect) const;
		void Draw_Passenger_Pips(Point2D const & xy, Point2D const & offset, ShapeSet const * pip_shapes, Rect const & rect) const;
		void Draw_Tiberium_Pips(Point2D const & xy, Point2D const & offset, ShapeSet const * pip_shapes, Rect const & rect) const;
		void Draw_Mind_Control_Pips(Point2D const & xy, Point2D const & offset, ShapeSet const * pip_shapes, Rect const & rect) const;
		void Draw_Ammo_Pips(int pips, Point2D const & xy, Point2D const & offset, ShapeSet const * pips2, Rect const & rect) const;
		void Draw_Charge_Pips(int pips, Point2D const & xy, Point2D const & offset, ShapeSet const * pip_shapes, Rect const & rect) const;
		void Draw_Group_Number(Point2D const & bottomleft, Rect const & rect) const;
		void Scan_Threats_Falling(ThreatType method, int range, bool onlyenemy, ObjectClass const *& bestobject, int & bestval) const;
		void Scan_Threats_Underground(ThreatType method, int range, bool onlyenemy, ObjectClass const *& bestobject, int & bestval) const;
		void Scan_Threats_Air(ThreatType method, int mask, int range, bool onlyenemy, ObjectClass const *& bestobject, int & bestval) const;
		bool Scan_Threats_Ring(ThreatType method, int mask, int range, int crange, Cell const & cell, bool onlyenemy, int zone, ObjectClass const *& bestobject, int & bestval, AbstractClass *& found) const;
		void Scan_Threats_Full(ThreatType method, int mask, bool onlyenemy, int zone, Coord const & coord, ObjectClass const *& bestobject, int & bestval) const;
		bool Is_Bunkered(void) const { return(BunkerLinkedItem != NULL && RTTI != RTTI_BUILDING); }
		void Transfer_Slaves(TechnoClass * to);

		// The ring a DiskLaser weapon is drawing for this object's current shot.
		DiskLaserClass DiskLaser;

		// The Ares AttachEffect instances on this object.
		AttachedEffectsClass AttachedEffects;

		// The Phobos shield on this object, empty unless its type has a ShieldType.
		ShieldClass Shield;

		// The countdown to erasing the next passenger, for a type with PassengerDeletion.* keys (Phobos).
		PassengerDeletionTimer PassengerDeletion;

		// The object's Phobos laser trails. Draw-only; not saved.
		LaserTrailsClass LaserTrails;

		// The vehicle this object holds with a locomotor warhead, the object holding this one, whether
		// this one is being held, whether it was let go and may hand its locomotor back on landing
		// (IsLetGoByLocomotor, 0x6AE), and whether it is falling after a let go in the air (IsCrashing, 0x425).
		TechnoClass * LocomotorTarget;
		TechnoClass * LocomotorSource;
		bool IsAttackedByLocomotor;
		bool IsLetGoByLocomotor;
		bool IsCrashing;

		// The unit this object tipped with a DirectRocker warhead, or the firer that tipped this one (DirectRockerLinkedUnit, 0x4699AD).
		// While the link stands, a unit that is not Pushy takes no click orders and does not move, and a vehicle cannot fire.
		FootClass * DirectRockerLinkedUnit;

		// The object and house that held this one, as they are credited with what it crushes when it lands.
		TechnoClass * LetGoBy;
		HouseClass * LetGoByHouse;
		bool Crush_On_Landing(void);
		void Explode_On_Landing(void);

		// The threat this object has added to the cell it stands in, so it can be taken back exactly.
		int ThreatPosed;
		void Update_Threat_In_Cell(void);
		void Release_Held_Vehicle(TechnoClass * holder);
		void Release_Locomotor(bool clear_target);
		void Imbue_Locomotor(TechnoClass * source, WarheadTypeClass const * warhead);

		// What divides the damage of a hit with the warhead from that house: the country, the crates, the attached effects and the rank.
		double Armor_Multiplier_Against(WarheadTypeClass const * warhead, HouseClass const * attacker);
		void Clear_Direct_Rocker_Link(void);

		// The frame this object can call its next airstrike, and the planes of the strike still out.
		int AirstrikeReadyFrame;
		std::vector<AircraftClass *> AirstrikePlanes;
		// False while every AirstrikePlanes list is empty: a plane added to one and a load set it, a cleared scenario resets it.
		static bool AirstrikesExist;
		void Call_Airstrike(AbstractClass * target);
		void Retire_Airstrike_Planes(void);
		void Abort_Airstrike(bool owner_lost);
		virtual void Detach_All(bool all=true) override;
		void Start_Airstrike_Recharge(void);
		bool Is_Airstrike_Recharging_For(AbstractClass const * target) const;
		bool Shows_Airstrike_Recharge_Line(void) const;

		// The object the last airstrike was called or redirected onto, until this object changes its target (AirstrikeClass +0x50).
		TechnoClass * AirstrikeTarget;

		// The airstrike designator that marks this structure, and the structure this object's airstrike marked (both NULL when none).
		TechnoClass * AirstrikeMarkedBy;
		TechnoClass * AirstrikeMarkedTarget;

		// While a structure is marked, the mark timer runs and the tint stage and its timer step the structure's brightness pulse.
		CDTimerClass<FrameTimerClass> AirstrikeMarkTimer;
		CDTimerClass<FrameTimerClass> AirstrikeTintTimer;
		int AirstrikeTintStage;
		void Mark_Airstrike_Target(AbstractClass * target);
		void Clear_Airstrike_Designation(void);

		// The structure this object drains, the object draining this one, and the animation shown while draining.
		TechnoClass * DrainTarget;
		TechnoClass * DrainingMe;
		AnimClass * DrainAnim;
		// False while no object can have a DrainingMe: Start_Drain and a load set it, a cleared scenario resets it.
		static bool DrainsExist;
		void Start_Drain(TechnoClass * target);
		void Stop_Drain(void);

		/*
		 * The weapon a multi-turret object fires, and a gattling object's stage and spin. The
		 * turret's animation frame advances while a gattling object spins, and while any other
		 * object fires or rearms.
		 */
		int CurrentWeaponNumber;
		int CurrentTurretNumber;

		// The rate of fire the current charge turret rearm started with, in frames.
		int ChargeTurretDelay;

		// The delays and the burst of a weapon with Phobos keys.
		FiringStateClass FiringState;
		int CurrentGattlingStage;
		int GattlingValue;
		int TurretAnimFrame;

		// The frame this object last fired a shot on.
		int LastFireFrame;

		// The open-topped transport this object rides and fires from, if any.
		TechnoClass * Transporter;
		bool IsInOpenToppedTransport;

		// True while a soldier is being set down on the map and enters its idle mode (gamemd TechnoClass+0x1F8). A teleport it is ordered then clears the occupants off its destination cell. Only set inside Unlimbo, so it is not saved.
		bool IsBeingPlaced;

		/*
		 * Temporal weapons: the warp this object holds when its primary warhead is Temporal, the
		 * owner of the warp counting this object down, and whether a warp holds this object.
		 */
		std::optional<TemporalClass> TemporalImUsing;
		TechnoClass * WarpedBy;
		bool IsBeingWarpedOut;

		// Parasites: the one this object is when its primary warhead is Parasite, and the one inside this object.
		std::optional<ParasiteClass> ParasiteImUsing;
		TechnoClass * ParasiteEatingMe;

		// Until this frame no parasite weapon fires at this foot object, because a parasite has just leapt at it.
		int ParasiteLeapFrame;

		// The team this object was on when a LimboLaunch shot took it off the map (RejoinTeamIfLimboed). Cleared when that team is deleted.
		TeamClass * OldTeam;

		// The soldier and house this object looks like to houses that are not its owner's allies.
		InfantryTypeClass const * DisguiseType;
		HouseClass * DisguiseHouse;
		// A RemoveDisguise warhead (Phobos) has taken a PermaDisguise object's disguise, which then does not come back.
		bool IsPermaDisguiseRemoved;

		// The Ivan bomb on this object: who planted it, for which house, and when it goes off (BombDetonateFrame is -1 with no bomb).
		TechnoClass * BombOwner;
		HouseClass * BombHouse;
		int BombPlantFrame;
		int BombDetonateFrame;

		// A death bomb has no timer: it goes off when this object dies or the planter's house sets it off (Ares IvanBomb.DeathBomb).
		bool IsDeathBomb;

		// The weapon that planted the bomb, whose IvanBomb keys it follows. NULL for a bomb that follows the rules' settings alone.
		WeaponTypeClass const * BombWeapon;

		// The vehicle lost its driver to a weapon or a trigger and nobody has taken it over since (Ares KillDriver).
		bool IsDriverKilled = false;

		// What the object remembers for the keys in TClass->TechnoKeys.
		Boxed<PhobosTechnoState> TechnoState;
		AudioHandle BombSound;

		/*
		 * A berzerk object no longer spares its allies when picking targets, fires twice as
		 * fast and ignores its owner's orders. BerzerkDuration counts the frames left, or is
		 * zero when the madness lasts for good.
		 */
		bool IsBerzerk;
		int BerzerkDuration;


		// The loop a spinning gattling weapon plays.
		AudioHandle GattlingSound;
		VocType GattlingVoc;
		bool IsGattlingSoundPlaying;

		// The TurretRotateSound playing while the turret turns.
		AudioHandle TurretSound;
		bool IsTurretSoundPlaying;

		/*
		 * The one voice reply this object has waiting, the reply its own voice channel last
		 * started, and that channel. A new reply replaces the waiting one, and starts only when
		 * the channel is idle (TechnoClass::QueueVoice, 0x708D90; TechnoClass::Update, 0x6F9E50). Audio only: none of
		 * these is saved or part of the checksum, so a loaded object has no reply waiting.
		 */
		VocType QueuedVoice;
		VocType PlayedVoice;
		AudioHandle VoiceChannel;

		/*
		 * This is where this object last plotted on the radar, in radar pixels. The radar's
		 * tracking table is keyed by it, so a moved object untracks here before plotting anew.
		 */
		Point2D RadarPos;

		/*
		**	The countries that have spied on this building, if in fact this is a building.
		**	Every house of a spying country shares the bit, as gamemd's DisplayProductionTo
		**	does, so a second house of that country also sees what the spy learned.
		*/
		CountrySet SpiedBy;

		void Look_Around(int sight_range, bool incremental, bool dontmap);

		/*
		**	If this object is part of a pseudo-team that the player is managing, then
		**	this will be set to the team number (0 - 9). If it is not part of any
		**	pseudo-team, then the number will be -1.
		*/
		int Group;

		/*
		**	For units in area guard mode, this is the recorded home position. The guarding
		**	unit will try to stay near this location in the course of it's maneuvers. This is
		**	also used to record a pending transport for those passengers that are waiting for
		**	the transport to become available. It is also used by harvesters so that they know
		**	where to head back to after unloading.
		*/
		AbstractClass * ArchivedTarget;

		/*
		**	This is the house that the unit belongs to.
		*/
		HouseClass * House;

		/*
		**	This records the current cloak state for this vehicle.
		*/
		CloakType Cloak;
		StageClass CloakingDevice;
		CDTimerClass<FrameTimerClass> CloakDelay;

		/*
		 * This shifts where this object samples the "predator" distortion pattern it is drawn
		 * with while cloaked, so that two cloaked objects do not shimmer in step.
		 */
		float PredatorOffset;

		/* (Targeting Computer)
		**	This is the target value for the item that this vehicle should ATTACK. If this
		**	is a vehicle with a turret, then it may differ from its movement destination.
		*/
		AbstractClass * TarCom;
		AbstractClass * SuspendedTarCom;

		/*
		 * This is the nose-up pitch of this aircraft, expressed in radians. A dropship pitches
		 * up as it flares to a stop, and counts as still moving until it eases level again.
		 */
		float PitchAngle;

		/*
		**	This is the arming countdown. It represents the time necessary
		**	to reload the weapon.
		*/
		CDTimerClass<FrameTimerClass> Arm;

		/*
		**	The number of shot this object can fire before running out of ammo. If this
		**	value is zero, then firing is not allowed. If -1, then there is no ammunition
		**	limit.
		*/
		int Ammo;

		// Frames left until the object regains one shot of ammunition (Reload=, EmptyReload= and ReloadIncrement=).
		CDTimerClass<FrameTimerClass> Reload;

		/*
		**	This is the amount of money spent to produce this object. This value really
		**	only comes into play for the case of buildings that have special "free"
		**	objects available when purchased at the more expensive rate.
		*/
		int PurchasePrice;

		/*
		 * These are the particle systems attached to this object -- one slot per kind, such as
		 * its damage smoke or the trail of its railgun. An occupied slot blocks another system
		 * of that kind, and for a weapon effect it also holds off the weapon that spawned it.
		 */
		ParticleSystemClass * ParticleSystems[ATTACHED_PARTICLE_COUNT];

		/*
		 * This is the sonic wave this object has in flight. A sonic weapon cannot fire again
		 * while its wave lives, so an object only ever has one of them in the air at a time.
		 */
		WaveClass * Wave;

		/*
		 * These are the angles this object is presently tipped at, expressed in radians --
		 * sideways rolls it about its length, forwards pitches it nose down. The rocking rates
		 * advance them each frame, and the object is drawn tipped to match.
		 */
		float AngleRotatedSideways;
		float AngleRotatedForwards;

		/*
		 * These are the rates at which the object is presently tipping, expressed in radians of
		 * rotation per game frame. Something jolting the object sets them, and each frame they
		 * are eased back toward zero so that the rocking dies away of its own accord.
		 */
		float RockingSidewaysPerFrame;
		float RockingForwardsPerFrame;

		/*
		 * If infantry has taken this object over, then this records the type of infantry that
		 * entered it. The same soldier steps back out if the object is later destroyed, and a
		 * hijacked vehicle counts against that infantry type's build limit while it lives.
		 */
		InfantryType EnteredByInfType;

		// The pilots that vehicle thieves have killed inside this object, which no longer try to escape it, or -1 for all of them (Ares VehicleThief.KillPilots).
		int PilotsKilled;

		/*
		**	This is a count of the # of loads of the various minerals that the
		**	unit has harvested.
		*/
		StorageClass Storage;

		/*
		 * This is the door, hatch, or bay of this object. It swings open and shut at the rate
		 * the object's type specifies, and whatever is trying to get out or in waits until this
		 * reports that the door has finished moving.
		 */
		DoorClass Door;

		/*
		 * This is the elevation of this object's gun barrel, which swings toward a desired
		 * pitch at its own rate just as a turret turns. Level is DIR_E, and artillery lowers
		 * the barrel back to its type's StartPitch once it has stopped firing.
		 */
		FacingClass BarrelPitch;

		/*
		**	This is the visible facing for the unit or building.
		*/
		FacingClass PrimaryFacing;

		/*
		**	This is the facing of the turret. It can be, and usually is,
		**	rotated independently of the body it is attached to.
		*/
		FacingClass SecondaryFacing;

		/*
		 * This is the index of the next shot within a burst, for those units or buildings that
		 * fire several shots in quick succession. It counts up as each shot leaves and wraps
		 * back to zero at the weapon's burst count. While it is part way through a burst the
		 * short burst rearm timing is used rather than the regular rate of fire, and alternate
		 * shots are fired from the opposite side of the barrel.
		 */
		int BurstIndex;

		// The segment of its RadialFireSegments fan that this object's next homing shot takes. It counts
		// up per shot and wraps to zero at the segment count (TechnoClass::Fire, 0x6FDD50).
		int RadialFireIndex;

		// The point of the SprayAttack ring that this object's last shot struck, from 0 (east) to 7.
		int SprayIndex;

		/*
		 * Losing a target partway through a burst starts this countdown. The burst keeps its
		 * next-shot index until a new target is acquired or the full rearm interval expires.
		 */
		bool IsBurstResetPending;
		CDTimerClass<FrameTimerClass> BurstResetTimer;

		// AutoDeath (Phobos): the frame AutoDeath.AfterDelay runs out, or -1 before its count starts; whether an owner
		// change has marked the object to die on its next check; and whether it has been on the map, so that it is still
		// checked as a passenger.
		int AutoDeathFrame;
		bool IsAutoDeathPending;
		bool IsAutoDeathTracked;

		// The bursts without animations left of AnimList.CreationInterval (Phobos), over all the warheads this object fires.
		int BlastAnimWait = 0;

		::UnitState UnitState;

		// MindControl.ThreatDelay (Phobos): the frame from which the former allies of a unit under mind control aim at it on their own.
		int ControlledThreatFrame = 0;
		bool Is_Spared_After_Capture(TechnoClass const * shooter) const;

		// The number of times the selection was cleared when the object left the map with a shot that it was selected for, or -1. It is
		// selected again on landing when the selection was not cleared since (Phobos UnlimboDetonate). Not part of the simulation.
		int SelectionAtShot = -1;
		bool Is_Selected_When_Landed(void);

		/*
		 * This is the countdown that keeps the targeting laser drawn from this object to
		 * whatever it is shooting at. It is restarted with every shot, but only for the object
		 * types that sport such a laser and only while the player is in control of them.
		 */
		CDTimerClass<FrameTimerClass> TargetingLaserTimer;

		/*
		 * This is the index used to pick which of a weapon's several firing sounds this object
		 * plays. It is rolled once when the object is created and never rerolled, so each
		 * object keeps one voice out of the selection instead of every one sounding alike.
		 */
		unsigned short SoundRandomSeed;

		/*
		 * This is the screen row below which a sinking object is clipped away, recalculated as
		 * it is drawn. Cutting the image off rather than shrinking it is what makes the object
		 * appear to slide beneath the surface. Only drawing reads and writes it, so it is left out of the
		 * sync checksum and of game state snapshots; a save keeps it so that a load shows the same
		 * waterline. 0 means the object has not been drawn sinking yet.
		 */
		mutable short SinkingYOffset;

		/*
		 * If this object is sinking out of sight, as a vehicle does when it breaks through the
		 * ice, then this flag will be true. A sinking object keels forward, is clipped off at
		 * the waterline, and is stunned so that it takes no further orders on the way down.
		 */
		bool IsSinking;

		/*
		 * If this object should call the rest of its base to its aid when attacked, then this flag
		 * will be true. It is the per-object counterpart of the type's IsToProtect.
		 */
		bool IsNeedingRescue;

		/*
		**	If this techno object has detected that it has outlived its
		**	purpose, then this flag will be true. Such object will either
		**	be sold or sacrificed at the first opportunity.
		*/
		bool IsUseless;

		/*
		**	This flag will be true if the object has been damaged with malice.
		**	Damage received due to friendly fire or wear and tear does not count.
		**	The computer is not allowed to sell a building unless it has been
		**	damaged with malice.
		*/
		bool IsTickedOff;

		/*
		**	If this object has inherited the ability to cloak, then this bit will
		**	be set to true.
		*/
		bool IsCloakable;

		/*
		**	If this object is designated as special then this flag will be true. For
		**	buildings, this means that it is the primary factory. For units, it means
		**	that the unit is the team leader.
		*/
		bool IsLeader;

		/*
		**	Certain units are flagged as "loaners".  These units are typically transports that
		**	are created solely for the purpose of delivering reinforcements.  Such "loaner"
		**	units are not owned by the player and thus cannot be directly controlled.  These
		**	units will leave the game as soon as they have fulfilled their purpose.
		*/
		bool IsALoaner;

		/*
		**	Once a unit enters the map, then this flag is set. This flag is used to make
		**	sure that a unit doesn't leave the map once it enters the map.
		*/
		bool IsLocked;

		/*
		**	The recoil of the turret body and of the barrel. Both start when the object fires,
		**	if its type sets TurretRecoil=yes, and the draw moves each part by its travel.
		*/
		TechnoRecoilState TurretRecoil;
		TechnoRecoilState BarrelRecoil;

		/*
		**	If this unit is "loosely attached" to another unit it is given special
		**	processing. A unit is in such a condition when it is in the process of
		**	unloading from a transport type object. During the unloading process
		**	the transport object must stay still until the unit is free and clear.
		**	At that time it radios the transport object and the "tether" is broken -
		**	freeing both the unit and the transport object.
		*/
		bool IsTethered;

		/*
		**	Is this object owned by the player?  If not, then it is owned by the computer
		**	or remote opponent. This flag facilitates the many logic differences when dealing
		**	with player's or computer's units or buildings.
		*/
		bool IsOwnedByPlayer;

		/*
		**	The more sophisticated game objects must keep track of whether they are discovered
		**	or not. This is because the state of discovery can often control how the object
		**	behaves. In addition, this fact is used in radar and user I/O processing.
		*/
		HouseSet DiscoveredBy;

		/*
		**	Some game objects can be of the "lemon" variety. This means that they take damage
		**	even when everything is ok. This adds a little variety to the game.
		*/
		bool IsALemon;

		/// Unused
		unsigned char UnusedCooldown;

		/// Unused
		unsigned char Unused1;

		/*
		 * This is the bonus added to this object's sight range, expressed as a percentage of
		 * the range its type normally has. An object standing high up can see further, so the
		 * bonus is derived from its height each time it looks, and a bonus that has grown since
		 * the last look forces a full reveal rather than an incremental one.
		 */
		char SightIncrease;

		/*
		 * These flags control whether this object may be drafted into a team. Both are true by
		 * default and both travel with the object in the scenario, so a map can hold a
		 * particular unit back from teams without changing its type.
		 */
		bool IsTeamRecruitable;			/// For teams built from a team type.
		bool IsAutocreateRecruitable;	/// For teams the computer autocreates.

		/*
		 * If this object is currently listed in the radar's tracking table, then this flag will
		 * be true. That table is what lets the radar tell what is standing at a given radar
		 * pixel, and this flag keeps an object from being entered or removed from it twice.
		 */
		bool IsRadarTracked;

		/*
		 * If this unit is being carried by a transport, then this flag will be true. The unit
		 * is in "limbo" while it rides, so the flag serves to lift its shadow clear of the
		 * transport carrying it.
		 */
		bool IsInTransport;

		/*
		 * If this object is tumbling freely, as a shot down aircraft does on its way to the
		 * ground, then this flag will be true. While it is set the rocking angles are advanced
		 * without the clamping and damping that would otherwise settle the object level again.
		 */
		bool IsRocking;

		/*
		 * If this object is carrying out the patrol mission, then this flag will be true. It
		 * is cleared when the player hands the object an ordinary waypoint path, which is how
		 * a patrol is broken off in favor of a one way trip.
		 */
		bool IsOnPatrol;

		/*
		 * If the waypoint path this object is following is a patrol loop rather than a one
		 * shot route, then this flag will be true. It keeps the patrol cursor offered over the
		 * map so that further legs can be added without holding the modifier keys down.
		 */
		bool IsOnWaypointPatrol;

		/*
		 * This is the building this object still means to enter, remembered while it moves to
		 * a spot nearby because the bay was busy when it asked. The object tries again once it
		 * has stopped moving, and the reference is dropped once it gets in.
		 */
		ObjectClass * NearbyObject;

		/*
		 * This is the number of game frames this object remains stunned, counted down one per
		 * frame. A stunned object cannot move, fire, or produce, which is how an EM pulse and
		 * a plunge through the ice take their victims out of the fight.
		 */
		int StunDuration;

		// What a trigger action has this object leave behind when it is destroyed (Phobos): a crate of this kind, DEATH_CRATE_OF_TYPE for
		// what its type says, or DEATH_CRATE_NONE.
		static constexpr int DEATH_CRATE_OF_TYPE = -1;
		static constexpr int DEATH_CRATE_NONE = -2;
		int DeathCrate;

		// The frames left before this object may fire again after a DisableWeapons.Duration hit (Ares). It reloads, picks
		// targets and acquires them meanwhile.
		int WeaponsDisabledFrames;

		// The warhead of the hit this object is taking, for the death announcement that follows the hit; NULL outside one.
		WarheadTypeClass const * DamageWarhead;

		// A PoweredUnit object without a working control structure is shut down: it cannot move or fire.
		bool IsDeactivated;

		/*
		 * This is a list of bits of which houses have attached a "limpet" drone to this
		 * object. A house that has limpeted an object sees whatever that object sees, so the
		 * drone serves as a spy that travels along with its victim.
		 */
		HouseSet LimpetType;

		/*
		 * This is the speed penalty imposed by an attached limpet drone, expressed as a
		 * fraction of the object's normal speed. It slows the rate at which the body and
		 * turret turn as well, so a limpeted vehicle is sluggish as well as watched.
		 */
		float LimpetSpeedFactor;

		/*---------------------------------------------------------------------
		**	Constructors, Destructors, and overloaded operators.
		*/
		TechnoClass(HouseClass* house=0);
		virtual ~TechnoClass(void) override;

		virtual void Serialize(SaveStreamClass & stream) override;

		/*
		**	Query functions.
		*/
		virtual void Compute_CRC(CRCEngine &) const override;
		virtual TechnoTypeClass const * Techno_Type_Class(void) const override;

		ConvertClass * Palette_Converter(int red = 0, int green = 0, int blue = 0) const;
		ConvertClass * Remap_Converter(void) const;

		virtual bool Is_Move_Override(void) const;
		virtual bool Is_Allowed_To_Recloak(void) const;
		virtual bool Can_Scatter(void) const;
		virtual bool Is_In_Team(void) const;
		virtual bool Should_Self_Heal_Now(void) const;
		virtual bool Is_Voxel_Loaded(void) const;
		virtual bool Is_Ready_To_Move(void) const;
		virtual bool Is_Ready_To_Cloak(void) const;
		virtual bool Should_Uncloak(void) const;
		bool Is_Self_Cloak_Blocked(void) const;
		bool Is_Cloak_Suppressed(void) const;
		virtual DirType Turret_Facing(void) const;
		virtual bool Is_Weapon_Equipped(void) const;
		bool Is_Combat_Unit(void) const;
		virtual bool Is_On_Elevation(void) const;
		virtual double Tiberium_Load(void) const;
		virtual double Weed_Load(void) const;
		virtual int Pip_Count(void) const;
		virtual int Refund_Amount(void) const;
		virtual int Risk(void) const;
		virtual bool Is_In_Same_Zone_As(ObjectClass const * object) const;
		virtual DirType Barrel_Pitch(AbstractClass * target) const;
		virtual bool Is_In_Same_Zone(Coord const & coord) const;

		virtual int How_Many_Survivors(void) const;
		virtual void Scatter_Incoming_Infantry(void) const;
		int What_Weapon_Should_I_Use(AbstractClass * target) const;
		WeaponTypeClass const * Weapon_Against(AbstractClass * target) const;	// NULL when the selected slot is empty.
		bool Is_Firing_Garrison(void) const;
		int Naval_Weapon(TechnoClass const * target) const;
		void Set_Turret_Weapon(int position);
		void Receive_Gunner(FootClass * gunner);
		void Remove_Gunner(FootClass * gunner);
		bool Temporal_AI(void);

		/*
		 * Is a chrono teleport holding this object? Its AI waits while the teleport runs.
		 */
		virtual bool Is_Chrono_Warping(void) const {return(false);}
		// Warping out, or held by a chrono teleport.
		bool Is_Warp_Fading(void) const {return(IsBeingWarpedOut || Is_Chrono_Warping());}
		// Ordered to chronoshift and still waiting on its cell: gamemd's IsImmobilized flag (0x27C), set by the chrono order and cleared when the unit leaves.
		bool Is_Chrono_Immobilized(void) const {return(IsBeingWarpedOut && Is_Chrono_Warping());}
		void Plant_Bomb(TechnoClass * planter, WeaponTypeClass const * weapon = NULL);
		int Bomb_Delay(void) const;
		bool Can_Detonate_Bomb(void) const;
		bool Is_Disguised_To_Player(void) const;
		int Disguise_Cycle(void) const;
		bool Is_Shown_In_Disguise(void) const;
		int Disguise_Shimmer_Flags(void) const;
		static int Shimmer_Flags(int cycle);
		void Clear_Disguise(void);
		bool Looks_Friendly_To(HouseClass const * viewer) const;
		bool Is_Bomb_Visible(void) const;
		void Fire_Death_Weapon(void);
		// Sets off the weapon's projectile at this object's centre, with this object as the firer.
		void Detonate_Weapon_On_Self(WeaponTypeClass * weapon, int damage);
		// The same with another firer, or with none and the house the blast is credited to. The projectile is placed at the
		// centre first, unless at_centre is false: gamemd's death weapon detonates a projectile that still sits at 0,0,0.
		void Detonate_Weapon_On_Self(WeaponTypeClass * weapon, int damage, TechnoClass * firer, HouseClass * house, bool at_centre = true);
		// The armor a warhead meets when it is aimed at this object: an active Phobos shield's unless the warhead penetrates it.
		ArmorType Targeting_Armor(WarheadTypeClass const * warhead) const;
		void Play_Transport_Sound(bool entering) const;
		void Kill_All_In(CargoClass & cargo, TechnoClass * source);
		void Kill_Passenger(FootClass * foot, TechnoClass * source);
		void Detonate_Bomb(void);
		void Disarm_Bomb(void);
		void Take_Over_Bomb(TechnoClass & from);
		void Gattling_Rate_Up(int frames);
		void Gattling_Rate_Down(int frames);
		int const * Gattling_Stages(void) const;
		void Stop_Gattling_Sound(void);
		void Reset_Gattling(void);
		void Stop_Turret_Sound(void);
		virtual int Get_Collateral_Damage(void) const;
		virtual int Get_Z_Adjust(void) const;
		int Draw_Z_Adjust(void) const;
		bool Is_Z_Fudge_Bridge(void) const;
		bool Was_Z_Fudge_Bridge(void) const;
		int Get_Z_Fudge_Column(void) const;
		int Get_Z_Fudge_Column(bool under_bridge) const;
		int Get_Z_Fudge_Tunnel(void) const;
		int Get_Z_Fudge_Cliff(void) const;
		virtual ZGradientType Get_Z_Gradient(void) const {return(ZGRAD_90DEG);}

		virtual BuildingClass * Find_Docking_Bay(BuildingTypeClass const * b, bool friendly = false, bool unoccupied = false) const;
		long long Dock_Distance(BuildingClass const * building) const;
		BuildingClass * Find_Docking_Bay(TypeList<BuildingTypeClass const *> const & list, bool friendly = false, bool unoccupied = false, long long * distance = NULL) const;
		virtual Cell Find_Exit_Cell(TechnoClass const * techno) const;
		virtual Coord Turret_Coord(int which=0, TPoint3D<int> base=TPoint3D<int>(0, 0, 0)) const;
		TPoint3D<int> Weapon_FLH(int which) const;
		void Raise_Combat_Alert(WarheadTypeClass const * warhead, TechnoClass const * source, HouseClass const * sourcehouse);
		bool Is_Line_Below_Ground(Coord const & source, AbstractClass const * target, WeaponTypeClass const * weapon) const;
		Coord FLH_Coord(TPoint3D<int> flh, bool on_turret, int turret = 0) const;
		void Interceptor_AI(void);
		int Passenger_Seat(FootClass const * passenger) const;
		virtual FacingType Desired_Load_Dir(ObjectClass * , Cell & moveto) const;
		virtual DirType Fire_Direction(void) const;
		virtual InfantryTypeClass const * Crew_Type(void) const;

		virtual bool Can_Attack_Now(void) const;
		virtual bool Can_Deploy_Now(void) const;
		bool Can_Be_Selected_Now(void) const;
		virtual bool Is_Immobilized(void) const;
		virtual int Get_Max_Speed(void) const;
		virtual int Rearm_Delay(int which=0) const;
		virtual int Threat_Range(int control) const;
		virtual bool Is_Allowed_To_Leave_Map(void) const;

		virtual bool Is_Radar_Visible(DetectedType & detected) const;
		virtual bool Is_Sensed_By_Player(void) const;

		// DrainMoneyDisplay (Phobos): shows credits a drainer took from this structure over the drainer and, as its type says, over this.
		void Show_Drain_Money(int amount) const;
		virtual bool Is_Sensed_By_House(HouseClass const * house) const;
		virtual bool Is_Renovator(void) const;
		virtual void Advance_Waypoint_Path(void);

		bool Is_Allowed_To_Retaliate(TechnoClass const * source, WarheadTypeClass const * warhead) const;
		virtual bool Is_Players_Army(void) const override;
		int Combat_Damage(int which=-1) const;
		ThreatType Heal_Threats(void) const;
		bool Heals_By_Verses(void) const;
		bool Boards_Instead_Of_Healing(ObjectClass const * object) const;
		bool Can_Heal(ObjectClass const * object) const;

		Cell Nearby_Location(TechnoClass const * from=NULL) const;
		//bool Is_Visible_On_Radar(void) const;
		int Anti_Air(void) const;
		int Anti_Armor(void) const;
		int Anti_Infantry(void) const;
		int Time_To_Build(void) const;
		virtual ActionType What_Action(ObjectClass const *, bool disallow_force = false) const override;
		ActionType Refuse_Immune_Target(ObjectClass const & object, ActionType action) const;
		virtual ActionType What_Action(Cell const &, bool check_fog = false, bool disallow_force = false) const override;

		virtual HousesType Owner(void) const override;
		virtual HouseClass * Owner_HouseClass(void) const override;
		HouseClass * Original_Owner(void) const;
		virtual bool Can_Player_Fire(void) const override;
		virtual bool Can_Player_Move(void) const override;
		virtual bool Can_Repair(void) const override;
		virtual int Value(void) const override;
		virtual int Get_Ownable(void) const override;
		virtual VisualType Visual_Character(bool raw = false, HouseClass const * = NULL) const override;

		/*
		**	User I/O.
		*/
		virtual void Clicked_As_Target(int count = 7) override;
		virtual bool Select(void) override;
		virtual void Response_Select(void);
		virtual void Response_Move(void);
		virtual void Response_Attack(void);
		VocType Weapon_Attack_Voice(AbstractClass * target) const;
		bool May_Speak(void) const;
		void Queue_Voice(VocType voc);
		void Voice_AI(void);
		void Order_Voice(MissionType mission, AbstractClass * target, AbstractClass const * destination = NULL);
		virtual VocType Deploy_Voice(void) const;
		bool Can_Attack_Move(void) const;
		MissionType Attack_Move_Order(MissionType mission, AbstractClass const * target, AbstractClass const * destination) const;
		bool Is_Attack_Moving(void) const;
		// The mission an order event gives this object for the order's mission (gamemd vtable FootClass::RespondMegaEventMission);
		// a structure takes the order's mission as it is.
		virtual MissionType Respond_Mega_Mission(MissionType mission, AbstractClass *, AbstractClass *) {return(mission);}
		virtual bool Has_Mega_Mission(void) const {return(false);}
		bool Is_Attack_Move_Aggressive(void) const;
		int Attack_Move_Targeting_Delay(void) const;
		virtual void Player_Assign_Mission(MissionType order, AbstractClass * target=NULL, AbstractClass * destination=NULL);
		Coord Predict_Target_Coord(void) const;

		/*
		**	Combat related.
		*/
		double Area_Modify(Cell const & cell) const;
		void Base_Is_Attacked(TechnoClass const * enemy);
		bool Has_Anti_Air_Weapon(int slot) const;
		void Kill_Cargo(TechnoClass * source);
		bool Abduct(AbstractClass * target, WeaponTypeClass const * weapon);
		bool Can_Fit_Passenger(ObjectClass const * passenger) const;
		virtual void Record_The_Kill(TechnoClass * source) override;
		virtual void Record_The_Kill_By_House(HouseClass * house) override;
		void Credit_Let_Go_Kill(ObjectClass * victim, bool fallback_to_self);
		void Release_Warp(void);
		void Powered_Unit_AI(void);
		void Stop_And_Guard(void);
		bool Has_Operator(void) const;
		void Spring_Kill_Events(bool credited);
		void Spring_Destroyed_By_House(TechnoClass * source, HouseClass const * house);
		void Count_The_Kill(HouseClass * killer_house);
		void Pay_Bounty(TechnoClass * source) const;
		virtual void Reduce_Ammunition(int rounds);
		int Rounds_Per_Shot(WeaponTypeClass const * weapon) const;
		void Reload_Ammunition(void);
		void Start_Reloading(void);
		virtual bool Target_Something_Nearby(Coord const & coord, ThreatType threat=THREAT_NORMAL, bool estimate=false);
		bool Target_And_Estimate_Damage(Coord const & coord, ThreatType threat);
		bool Targeting_Timer_Finished(void) const { return(TargetingTimer.Value() == 0); }
		bool Can_Passive_Acquire_Targets(void);
		bool Can_Opportunity_Fire(void);
		bool Opportunity_Fire(void);
		void Shorten_Targeting_Delay(void);
		virtual void Stun(void);
		virtual bool In_Range(Coord const & coord, int which=0) const override;
		virtual bool In_Range(AbstractClass * target, int which=0) const;
		bool Is_Close_Enough(AbstractClass * target, int which=0) const;
		bool Is_Close_Enough_With_Selected_Weapon(AbstractClass * target) const;
		bool Clear_Line_Of_Fire(Coord const & source, AbstractClass const * target, WeaponTypeClass const * weapon) const;
		Coord Fire_Origin(AbstractClass const * target, WeaponTypeClass const * weapon) const;
		int Elevation_Range_Bonus(AbstractClass const * target, bool withheight = true) const;
		virtual void Death_Announcement(TechnoClass const * source=0) const = 0;
		virtual FireErrorType Can_Fire(AbstractClass * target, int which=0) const;
		virtual AbstractClass * Greatest_Threat(ThreatType threat, Coord const & coord, bool) const;
		virtual void Assign_Target(AbstractClass * target);
		virtual void Override_Mission(MissionType mission, AbstractClass * tarcom, AbstractClass * navcom) override;
		virtual bool Restore_Mission(void) override;
		virtual BulletClass * Fire_At(AbstractClass * target, int which=0);
		void Fire_Shots_At(AbstractClass * target, int which);
		int Fire_Damage(WeaponTypeClass const * weapon) const;
		double Firepower_Multiplier(void) const;
		int Estimated_Damage(TechnoClass const * target, WeaponTypeClass const * weapon) const;
		virtual int Weapon_Range(int which) const override;
		int Modified_Weapon_Range(WeaponTypeClass const * weapon) const;
		int Modified_Range(int range, WeaponTypeClass const * weapon) const;
		bool Acquires_Curtained(WeaponTypeClass const & weapon) const;
		bool Attacks_Friends(TechnoClass const * target = nullptr) const;
		// Whether the object picks an unarmed structure as a target on its own.
		bool Acquires_Harmless(TechnoClass const * structure) const;

		// The mounting of a weapon for the shot at that place in a burst.
		Coord Mounting_Coord(int which, int burst_index) const;
		virtual bool Captured(HouseClass * newowner);
		virtual bool Set_Owning_House(HouseClass * newowner, bool announce);
		void Set_Owner(HouseClass * newowner);
		virtual void Laser_Zap(AbstractClass * target, int which, WeaponTypeClass const * weapon, Coord const & source_coord);
		void Electric_Zap(AbstractClass * target, int which, WeaponTypeClass const * weapon);
		virtual void Rock(Coord const & coord, float force, bool direct = false);
		virtual WeaponDataStruct const * Get_Class_Weapon_Data(int which=0) const;
		virtual bool Is_Turret_Equipped(void) const;
		int Get_Sight_Bonus(Coord const & coord) const;
		static void Remove_Target(AbstractClass * target);
		bool Has_Ability(AbilityType ability) const;
		bool Is_Immune_To_EMP(void) const;
		bool Is_Immune_To_Radiation(void) const;
		bool Is_Tiberium_Proof(void) const;
		bool Is_Warpable(void) const;
		bool Is_Immune_To_Poison(void) const;
		bool Is_Immune_To_Psionic_Weapons(void) const;
		bool Is_Immune_To_Psionics(void) const;
		bool Is_Immune_To_Berserk(void) const;
		bool Should_Use_High_Arc(int which) const;
		double Target_Threat(ObjectClass * target, Coord const & firing_coord = COORD_NONE, std::optional<int> known_weapon_index = std::nullopt) const;

		virtual ResultType Take_Damage(int & damage, int distance, WarheadTypeClass const * warhead, TechnoClass * source=0, bool forced=false, bool=false, HouseClass * sourcehouse=NULL) override;
		bool Is_Culled_By(WarheadTypeClass const * warhead, TechnoClass const * firer) const;
		void Convert_On_Promotion(int rank);
		bool Evaluate_Cell(ThreatType method, int mask, Cell const & cell, int range, TechnoClass const ** object, int & value, int zone=0) const;
		bool Is_Mind_Controlled_Passenger(void) const;
		bool Scan_Passes_Allied_Cells(void) const;
		bool Evaluate_Object(ThreatType method, int mask, int range, TechnoClass const * object, int & value, int zone=-1, Coord const & coord=COORD_NONE) const;
		bool Is_Repelled_Civilian(TechnoClass const * object) const;
		bool Passes_Before_Disguise_Roll(ThreatType method, int mask, int range, TechnoClass const * object, int zone, bool engineer, std::optional<int> & object_index) const;
		bool Passes_Candidate_Tests(ThreatType method, int mask, int range, TechnoClass const * object, int zone, bool engineer, std::optional<int> & object_index) const;
		bool Refuses_Ally_Unread(TechnoClass const * object, int zone, bool engineer) const;
		bool Is_Within_Scan_Range(int range, TechnoClass const * object, int which) const;
		bool Weapon_Acquires(TechnoClass const * object, int which) const;
		bool Range_Test_Reads_Line(int which) const;
		bool Passes_Mirage_Roll(TechnoClass const * object) const;
		bool May_Take_Structure(TechnoClass const * object) const;
		bool Passes_After_Disguise_Roll(ThreatType method, TechnoClass const * object, bool engineer) const;
		int Evaluate_Just_Cell(Cell const & cell) const;

		void Assign_Archive_Target(AbstractClass * target);
		AbstractClass * Fetch_Archive_Target(void) const { return(ArchivedTarget); }
		__declspec( property( get=Fetch_Archive_Target, put=Assign_Archive_Target) ) AbstractClass * ArchiveTarget;

		Coord Railgun_Beam_Damage(Coord & coord, AbstractClass *abstract, WeaponTypeClass *weapon);

		inline WeaponTypeClass * Get_Primary_Weapon(void) const { const WeaponDataStruct * wdata = Get_Class_Weapon_Data(0); return(wdata->Weapon); }
		inline WeaponTypeClass * Get_Secondary_Weapon(void) const { const WeaponDataStruct * wdata = Get_Class_Weapon_Data(1); return(wdata->Weapon); }
		__declspec( property( get=Get_Primary_Weapon) ) WeaponTypeClass * PrimaryWeapon;
		__declspec( property( get=Get_Secondary_Weapon) ) WeaponTypeClass * SecondaryWeapon;

		/*
		**	AI.
		*/
		virtual void Renovate(InfantryTypeClass const * engineer = NULL);
		virtual void AI(void) override;
		virtual bool Revealed(HouseClass * house) override;
		virtual RadioMessageType Receive_Message(RadioClass * from, RadioMessageType message, intptr_t & param) override;
		virtual void Cloaking_AI(bool=false);
		virtual void Rocking_AI(void);
		virtual void Try_To_Cloak(void);

		/*
		**	Scenario and debug support.
		*/
#ifdef _DEBUG
		virtual void Debug_Dump(MonoClass *mono) const override;
#endif

		/*
		**	Display and rendering support functionality. Supports imagery and how
		**	object interacts with the map and thus indirectly controls rendering.
		*/
		void Techno_Draw_Object(ShapeSet const * shapefile, int shapenum, Point2D const & drawpoint, Rect const & rect, Dir256 rotation=DIR_N, int scale=0x0100, int zadjust=0, ZGradientType zgrad=ZGRAD_GROUND, bool=false, int brightness=0, ShapeSet const * zshapefile=0, int zshapenum=0, Point2D zoff = Point2D(0,0), ShapeFlags_Type negflags=SHAPE_NORMAL) const;

		/*
		**	The parts of Techno_Draw_Object that a draw from a render item (renderscene.h) shares with it.
		*/
		static bool Visual_Shape_Flags(VisualType visual, bool cloak_staged, ShapeFlags_Type & flags);
		static void Draw_Shape_And_Shadow(VisualType visual, ConvertClass & converter, ShapeSet const * shapefile, int shapenum, Point2D drawpoint, Rect const & rect, ShapeFlags_Type flags, int zadjust, ZGradientType zgrad, int brightness, ShapeSet const * zshapefile, int zshapenum, Point2D zoff, bool shadow, int height, bool in_transport);
		// The drawer of a shape object that is not a structure: its house's colour scheme, or its disguise's.
		ConvertClass * Shape_Drawer(void) const;
		// The brightness an object is drawn at when its cell gives it the brightness: after a flash, the Iron Curtain and a tint.
		int Drawn_Brightness(int brightness) const;

		virtual void Draw_Pre_Render(Point2D const & point, Rect const & cliprect) const override;
		virtual void Draw_Post_Render(Point2D const & point, Rect const & cliprect) const override;
		void Draw_Bomb_Icon(Point2D const & point, Rect const & cliprect) const;
		// Draws a structure's repair wrench between the bomb icon and the rank insignia. Nothing else has one.
		virtual void Draw_Wrench_Icon(Rect const & cliprect) const {}
		virtual void Draw_Action_Line(void) const;

		virtual void Draw_Voxel(VoxelDataStruct const & voxeldata, int frame, int key, VoxelIndexClass * cache, Rect const & cliprect, Point2D const & point, Matrix3D const & matrix, int brightness, ShapeFlags_Type negflags) const;

		void Techno_Blit_Voxel(StaticBufferClass::Entry const & cache, Point2D const & point, Rect const & cliprect, ShapeFlags_Type flags, int brightness) const;
		void Techno_Draw_Voxel_Shadow(VoxelDataStruct const & voxeldata, int layer_index, int key, VoxelIndexClass * cache, Rect const & cliprect, Point2D const & point, Matrix3D const & matrix, bool force_cache, int layer_frame = 0) const;
		bool Techno_Draw_Cached_Voxel_Shadow(VoxelDataStruct const & voxeldata, int key, VoxelIndexClass * cache, Rect const & cliprect, Point2D const & point) const;
		SurfaceRegion Techno_Render_Voxel_Object(VoxelDataStruct const & voxeldata, Matrix3D const & matrix, Point2D const & point, Rect const & cliprect, int frame, ShapeFlags_Type flags, int brightness) const;
		SurfaceRegion Techno_Render_Voxel_Shadow(VoxelDataStruct const & voxeldata, Matrix3D const & matrix, Point2D const & point, Rect const & cliprect, int layer_index, ShapeFlags_Type flags, bool cached, int layer_frame = 0) const;

		bool Is_Decoration_Visible(void) const;
		// Does the house whose view the screen shows own the object? For a person who plays this is IsOwnedByPlayer.
		bool Is_Owned_By_View(void) const;
		bool Is_Hidden_Behind_Building(void) const;
		Point2D Pip_Origin(Point2D const & point) const;
		bool Pips_Visible_To_Player(void) const;
		virtual void Draw_Health_Bar_Old(Point2D const & point, Rect const & rect) const;
		virtual void Draw_Health_Bar(Point2D const & point, Rect const & rect) const;
		virtual void Draw_Pips(Point2D const & bottomleft, Point2D const & bottomright, Rect const & rect) const;
		// The picture of its insignia at a rank from 0 for a rookie to 2 for an elite, as its passengers and its weapon have it.
		InsigniaPicture Insignia_Shown(int rank, TechnoTypeClass const * type = NULL) const;
		virtual void Draw_Insignia(Point2D const & bottomleft, Point2D const & center, Rect const & rect) const;
		virtual void Draw_Radial_Indicator(void) const override;
		virtual void Draw_Text_Overlay(Point2D const & point1, Point2D const & point2, Rect const & rect) const;
		virtual void Hidden(void) override;
		void Forget_Human_Discovery(void);
		virtual bool Mark(MarkType mark=MARK_CHANGE) override;
		virtual int Exit_Object(TechnoClass *) override;
		virtual void Do_Uncloak(bool silent=false);
		void Sonar_Reveal(int frames);

		// The number of stages this object passes through as it cloaks and decloaks, and the sound it makes doing so.
		int Cloaking_Stages(void) const;
		void Play_Cloak_Sound(bool decloaking) const;
		virtual void Do_Cloak(bool silent=false);
		virtual void Do_Shimmer(void) override;
		int Get_Predator_Offset(void) const;
		void Set_Sinking_Waterline(int bottom) const;
		void Draw_Target_Laser(void) const;
		static void Draw_Double_Selection_Bracket(Coord const & coord1, Coord const & coord2, int color);
		static void Draw_Single_Selection_Bracket(Coord const & coord1, Coord const & coord2, int color);

		/*
		**	Movement and animation.
		*/
		virtual int Apparent_Brightness(int brightness = 1000) const;
		int Iron_Curtain_Brightness(int brightness) const;
		int Airstrike_Tint_Brightness(int brightness) const;
		int Level_Brightness(double multiplier, bool over_bridge) const;
		bool Is_Airstrike_Tinted(void) const;
		ConvertClass * Effect_Converter(ColorScheme * scheme) const;
		void Iron_Tint_AI(void);
		void Airstrike_Tint_AI(void);
		void Start_Turret_Recoil(void);
		void Turret_Recoil_AI(void);
		void Estimated_Health_AI(void);
		void Perma_Disguise_AI(void);
		void Turret_Number_AI(void);
		void Drain_AI(void);
		void Turret_Sound_AI(void);
		bool Bomb_AI(void);
		void Open_Topped_AI(void);
		void Promotion_AI(void);
		void Drop_Idle_Opportunity_Target(void);
		void Opportunity_Scan_AI(void);
		void Self_Heal_AI(void);
		void Drop_Unfit_Target(void);
		bool Is_Allied_Target_Meant(void) const;
		void Flash_AI(void);
		void Damage_Sparks_AI(void);
		void Stun_AI(void);
		bool Is_Iron_Curtained(void) const {return(IronCurtainTimer > 0);}
		void Attach_Warhead_Effects_To_Self(WarheadTypeClass const * warhead);
		void Stun_Self(WarheadTypeClass const * warhead);
		virtual void Iron_Curtain(int duration, HouseClass * source, bool force_shield);
		bool Is_Immune_To_Iron_Curtain(bool force_shield) const;
		bool Uses_No_Ammo_Weapon(void) const;
		int No_Ammo_Weapon_Against(AbstractClass * target) const;
		int Pick_Of_Many_Weapons(AbstractClass * target) const;
		bool Can_Strike_With(WeaponTypeClass const * weapon, AbstractClass * target) const;
		bool Takes_Airstrike(WarheadTypeClass const & warhead) const;
		ThreatType Weapon_Threats(void) const;

		// Whether one of the weapons the object chooses from answers the question.
		template<class TEST>
		bool Has_Weapon_That(TEST && test) const
		{
			for (int slot = 0; slot < TClass->Armed_Slots(); slot++) {
				WeaponTypeClass const * const weapon = Get_Class_Weapon_Data(slot)->Weapon;
				if (weapon != NULL && test(*weapon)) {
					return(true);
				}
			}
			return(false);
		}

		void Create_Initial_Payload(void);
		void Apply_Iron_Curtain_Warhead(WarheadTypeClass const * warhead, TechnoClass * source, HouseClass * sourcehouse);
		virtual bool Is_Ready_To_Random_Animate(void) const;
		virtual bool Random_Animate(void) {return(false);}
		virtual void Assign_Destination(AbstractClass * target, bool = true);
		virtual void Per_Cell_Process(PCPType why) override;
		virtual bool Enter_Idle_Mode(bool initial=false, bool = true);
		virtual void Look(bool incremental=false, bool dontmap=false) override;
		int Look_Range(void) const;
		HouseSet Look_Houses(void) const;
		HouseSet Own_Look_Viewers(void) const;
		bool Keeps_Watch(void) const;
		virtual void Radar_Track(void);
		virtual void Radar_Untrack(void);
		virtual void Plot_On_Radar(void) const;
		virtual void Update_Radar_Position(bool force_update=false);
		static void Set_Talker(TechnoClass * techno, TalkType bubble=TALK_NONE);
		static void Set_Action_Lines(bool on);
		void Remove_Damage_Particle(void);
		bool Enter_Object_Nearby(void);
		bool Move_To_Object_Nearby(void);

		/*
		**	Map entry and exit logic.
		*/
		virtual bool Limbo(void) override;
		virtual bool Unlimbo(Coord const & , Dir256 facing=DIR_N) override;
		virtual void Init(void) override;
		virtual void Detach(AbstractClass const * target, bool all) override;
		virtual void Delete_Me(void) override;

		/*
		 * This is the countdown that keeps the action line of a selected object on screen. It
		 * is restarted whenever the player issues an order, so the line showing where that
		 * order is headed fades away shortly after it has been read.
		 */
		static CDTimerClass<FrameTimerClass> ActionLineTimer;

		/*
		 * If the player has asked for action lines to be drawn, then this flag will be true.
		 * It follows the matching game option, so turning that option off suppresses the
		 * lines for every object at once.
		 */
		static bool ActionLines;

		// Objects of this type log each hit they take as DAMAGETRACE lines (autotest `damagetrace`); NULL logs none.
		static TechnoTypeClass const * TraceDamageType;
		static bool TraceAllDamage;	// `damagetrace *`: every object does

		static void Reset_Action_Line_Timer(void);

		/*
		 * These record the one talk bubble the game can display -- which bubble to draw, the
		 * object it hovers over, and how long it lingers. They are set together when a script
		 * puts words in an object's mouth and cleared together when it falls silent.
		 */
		static TalkType TalkBubbleType;
		static TechnoClass * TalkBubbleOwner;
		static CDTimerClass<SystemTimerClass> TalkBubbleTimer;

		/*
		**	Facing translation tables that fix the flaw with 3D studio when
		**	it renders 45 degree angles.
		*/
		static int const BodyShape[FACING_COUNT * 4];

	private:
		FireErrorType Weapon_Target_Refusal(WeaponTypeClass const * weapon, TechnoClass const * techno, AbstractClass * target, CellClass const * cellptr) const;
		AbstractClass * Spray_Or_Area_Fire_Target(AbstractClass * target, WeaponTypeClass const * weapon);
		AbstractClass * Area_Fire_Target(WeaponTypeClass const * weapon);
		bool Fire_Without_Projectile(AbstractClass * target, WeaponTypeClass * weapon, int which);
		void Apply_Shot_Effects(AbstractClass * target, WeaponTypeClass const * weapon);
		void Apply_Ballistic_Scatter(BulletClass const * bullet, Coord & displacement, Coord const & turret_coord, int which);
		DirType Launch_Direction(BulletClass * bullet, WeaponTypeClass const * weapon, Coord const & displacement, Coord & fire_coord, int & max_speed);
		bool Launch_Pitch(BulletClass const * bullet, int which, int max_speed, Coord displacement, Coord const & turret_coord, DirType & pitch) const;
		void Play_Fire_Anim_And_Sound(WeaponTypeClass const * weapon, int which, Coord const & fire_coord, BuildingClass * garrison, bool garrison_fire);
		void Start_Beam_Effects(AbstractClass * target, WeaponTypeClass const * weapon, int which, Coord const & fire_coord, Coord const & target_coord);
		bool Apply_Damage_Modifiers(int & damage, int distance, WarheadTypeClass const * & warhead, TechnoClass * source, bool & forced, bool negative, HouseClass * sourcehouse, bool & effects_apply, bool keep_zero);
		void Release_Dependents_On_Death(TechnoClass * source);
		void Play_Death_Voices(WarheadTypeClass const * warhead);
		void Spawn_Death_Debris(void);
};

/// <summary>
/// Gives every blit of one object's drawing the same depth adjustment. A vehicle's hull, turret,
/// barrel and shadow each ask for it, and nothing that decides it changes between them, so the
/// first ask works it out and the rest read it. Only open one where that holds: an aircraft is
/// lowered to the ground for its shadow, so its shadow and body must not share a scope.
/// </summary>
class ZAdjustOnceScope
{
	public:
		explicit ZAdjustOnceScope(TechnoClass const * object);
		~ZAdjustOnceScope();

		ZAdjustOnceScope(ZAdjustOnceScope const &) = delete;
		ZAdjustOnceScope & operator=(ZAdjustOnceScope const &) = delete;

	private:
		TechnoClass const * OuterObject;
		bool OuterKnown;
		int OuterValue;
};

inline bool TechnoClass::Is_Allowed_To_Leave_Map(void) const { return(false); }
inline bool TechnoClass::Is_Renovator(void) const { return(false); }
inline bool TechnoClass::Is_Turret_Equipped(void) const { return(TClass->IsTurretEquipped); }
inline bool TechnoClass::Is_Move_Override(void) const { return(false); }
inline bool TechnoClass::Is_In_Team(void) const { return(false); }
inline bool TechnoClass::Is_Ready_To_Move(void) const { return(true); }


inline DirType TechnoClass::Turret_Facing(void) const
{
	return(PrimaryFacing.Current());
}


inline WeaponDataStruct const * TechnoClass::Get_Class_Weapon_Data(int which) const
{
	if (Veterancy.Is_Elite()) {
		return(TClass->Get_Elite_Weapon(which));
	}

	return(TClass->Get_Weapon(which));
}


inline int const * TechnoClass::Gattling_Stages(void) const
{
	return(Veterancy.Is_Elite() ? TClass->EliteStage : TClass->WeaponStage);
}


inline void TechnoClass::Advance_Waypoint_Path(void)
{

}


inline void TechnoClass::Draw_Action_Line(void) const
{

}


inline bool TechnoClass::Is_In_Same_Zone_As(ObjectClass const * object) const
{
	return(true);
}


inline TechnoClass * AbstractClass::As_TechnoClass(void)
{
	TechnoClass * techno = ::Dynamic_Cast<TechnoClass *>(this);
	RTTI_CROSSCHECK(techno == dynamic_cast<TechnoClass *>(this));
	return(techno);
}


inline TechnoClass const * AbstractClass::As_TechnoClass(void) const
{
	TechnoClass const * techno = ::Dynamic_Cast<TechnoClass const *>(this);
	RTTI_CROSSCHECK(techno == dynamic_cast<TechnoClass const *>(this));
	return(techno);
}


/// <summary>
/// Selects several objects with one reply. Selecting through this scope lets the first object that is selected
/// speak, and keeps the rest quiet, as gamemd clears MoveFeedback after the first object of a group select. A
/// scope made with speaks false keeps every object quiet, as gamemd's type select does.
/// </summary>
class SelectionVoiceScope
{
	public:
		explicit SelectionVoiceScope(bool speaks = true)
		{
			AllowVoice = speaks;
		}

		~SelectionVoiceScope()
		{
			AllowVoice = true;
		}

		bool Select(ObjectClass * object)
		{
			bool const selected = object->Select();
			if (selected) {
				AllowVoice = false;
			}
			return(selected);
		}

		SelectionVoiceScope(SelectionVoiceScope const &) = delete;
		SelectionVoiceScope & operator=(SelectionVoiceScope const &) = delete;
};

bool Show_Airstrike_Recharge_Cue(void);
