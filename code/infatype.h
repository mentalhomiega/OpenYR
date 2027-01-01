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

#include "_infantr.h"
#include "techtype.h"

#include "infantry.hh"
#include "pip.hh"

/*
 * A frame-synced sound from a sequence's <Name>Sounds= key. Sound plays on the sequence
 * stage that equals Frame. A sequence keeps at most two.
 */
struct SequenceSoundStruct {
	int Count;
	int Frame[2];
	VocType Sound[2];
};

/***************************************************************************
**	The various unit types need specific data that is unique to units as
**	opposed to buildings. This derived class elaborates these additional
**	data types.
*/
class InfantryTypeClass : public TechnoTypeClass
{
		typedef TechnoTypeClass BASECLASS;

	public:
		/*
		**	This value represents the unit class. It can serve as a unique
		**	identification number for this unit class.
		*/
		InfantryType HeapID;

		/*
		**	When this infantry unit is loaded onto a transport, then this
		**	is the pip shape to use. Primarily, this is a color control.
		*/
		PipEnum Pip;

		/*
		**	This is an array of the various animation frame data for the actions that
		**	the infantry may perform.
		*/
		DoInfoStruct const * DoControls;

		/*
		 * Frame-synced sounds for each sequence, indexed like DoControls. They are audio only
		 * and are left out of the sync checksum.
		 */
		SequenceSoundStruct DoSounds[DO_COUNT];

		/*
		**	There are certain units with special animation sequences built into the
		**	shape file. These values tell how many frames are used for the firing animation.
		*/
		int FireLaunch;
		int ProneLaunch;
		int SecondaryLaunch;
		int SecondaryProneLaunch;

		/*
		 * These are the incidental voices this soldier mutters -- the first is idle chatter
		 * for when it is left unselected, the second a remark spoken as it leaves a transport.
		 */
		TypeList<int> VoiceComment;

		/*
		 * If this infantry type is a cyborg, then this flag will be true. A cyborg blows
		 * apart rather than falling over when killed, may go berzerk once half destroyed,
		 * and unlike flesh and blood it is susceptible to an EM pulse.
		 */
		bool IsCyborg;

		/*
		 * If this infantry type is immune to fear, then this flag will be true. Such a soldier
		 * never accumulates Fear, so it will neither cower nor run from what is shooting it.
		 */
		bool IsFearless;

		/*
		**	Does this infantry unit have crawling animation? If not, then this
		**	means that the "crawling" frames are actually running animation frames.
		*/
		bool IsCrawling;

		/*
		**	For those infantry types that can capture buildings, this flag
		**	will be set to true. Typically, this is the engineer.
		*/
		bool IsCapture;

		/*
		**	For infantry types that will run away from any damage causing
		**	events, this flag will be true. Typically, this is so for all
		**	civilians as well as the flame thrower guys.
		*/
		bool IsFraidyCat;

		// IsCow (Ares): the soldier idles like the cow and wanders more often. IsDesolator (Ares): its AreaFire deploy
		// weapon does not aim at its own cell. Each defaults to whether the type is named COW or DESO.
		bool IsCow;
		bool IsDesolator;

		/*
		 * The TiberiumProof flag. It is loaded and checksummed, but nothing acts on it: gamemd
		 * never reads it, and no infantry is hurt by standing in tiberium.
		 */
		bool IsTiberiumProof;

		/*
		**	This flags whether this infantry is actually a civilian. A
		**	civilian uses different voice responses, has less ammunition,
		**	and runs from danger more often.
		*/
		bool IsCivilian;

		/*
		**	If the infantry unit is equipped with C4 explosives, then this
		**	flag will be true. Such infantry can enter and destroy enemy
		**	buildings.
		*/
		bool IsBomber;

		// Does the player's attack order with this soldier show the Ivan bomb cursor?
		bool IsIvan;

		/*
		 * If this infantry type is an engineer, then this flag will be true. An engineer
		 * captures or repairs a building by walking into it, and is consumed in the process.
		 */
		bool IsEngineer;

		/*
		 * If this infantry type masquerades as somebody else, then this flag will be true. To
		 * every house but its owner it is drawn and named as the Disguise rule's type, and no
		 * enemy will willingly shoot at it.
		 */
		bool IsDisguised;

		/*
		 * If this infantry type spies on a building instead of capturing it, then this flag
		 * will be true. Walking into an enemy structure hands its intelligence over to the
		 * agent's house and consumes the agent.
		 */
		bool IsAgent;

		/*
		 * If this infantry type steals rather than fights, then this flag will be true. A
		 * thief hunts tiberium processing structures for want of a weapon, and seizes any
		 * enemy vehicle it can reach, being consumed in the exchange.
		 */
		bool IsThief;

		/*
		 * If this infantry type may commandeer enemy vehicles, then this flag will be true.
		 * It puts the capture cursor over a vehicle and, for a soldier with no weapon of its
		 * own, narrows the list of things worth attacking down to vehicles alone.
		 */
		bool IsVehicleThief;

		// CanDrive (Ares): this soldier can take over a vehicle whose owner may be driven from (HouseTypeClass::Can_Be_Driven)
		// and that is itself CanBeDriven, entering it as its driver.
		bool IsCanDrive;

		// VehicleThief.EnterSound (Ares): played where this soldier takes a vehicle over.
		VocType VehicleThiefEnterSound;

		// VehicleThief.LeaveSound (Ares): played where this soldier steps out of a destroyed vehicle it took.
		VocType VehicleThiefLeaveSound;

		// VehicleThief.BreakMindControl (Ares): may take a mind-controlled vehicle, freeing it from its controller.
		bool IsVehicleThiefBreakMindControl;

		// VehicleThief.OneTime (Ares): the soldier is used up by the theft and does not step out when the vehicle dies.
		bool IsVehicleThiefOneTime;

		// VehicleThief.KillPilots (Ares): how many of the vehicle's pilots the theft kills, so they cannot escape it later; -1 kills them all.
		int VehicleThiefKillPilots;

		// An Occupier=yes soldier can garrison a CanBeOccupied structure and fires OccupyWeapon,
		// or EliteOccupyWeapon at elite rank, from inside it.
		bool IsOccupier;

		// An Assaulter=yes soldier that is not an Occupier kills the occupants of a garrison of another house
		// when it moves in, and plays its primary weapon's AssaultAnim at each one.
		bool IsAssaulter;
		WeaponDataStruct OccupyWeapon;
		WeaponDataStruct EliteOccupyWeapon;

		// The figure a garrisoned structure draws for this soldier in its occupant pip row.
		PipEnum OccupyPip;

		// A Deployer=yes soldier digs in when told to deploy. With DeployFire=yes it fires the
		// weapon in slot DeployFireWeapon while dug in and its first weapon otherwise.
		bool IsDeployer;

		// A deployed soldier with DeployedCrushable=no cannot be crushed by a vehicle while dug in.
		bool IsDeployedCrushable;

		// A JumpJetTurn=yes jumpjet soldier turns its body toward its target while it hovers and
		// holds its fire until it has landed or settled. Without it the soldier is drawn facing the
		// target without turning.
		bool IsJumpJetTurn;

		// A slave shovels one bail of ore every HarvestRate frames.
		int HarvestRate;
		VocType DeploySound;
		VocType UndeploySound;

		// Played as an AmphibiousDestroyer soldier walks into water and as it walks back onto land.
		VocType EnterWaterSound;
		VocType LeaveWaterSound;

		/*
		 * The Doggie= flag. gamemd reads it (InfantryTypeClass::LoadFromINI, 0x5240A0) and no
		 * code uses it, so it changes nothing here either.
		 */
		bool IsDoggie;

		// A NotHuman= type leaves no body from the shared DeadBodies list when it dies.
		bool IsNotHuman;

		// NoSelfGuardArea= (Ares): a healer clicked on itself gets its ordinary self click, such as deploy, instead of guard area.
		bool IsNoSelfGuardArea;

		// UseOwnName= is read and kept. gamemd uses it to name a gunner vehicle's tooltip after its passenger; that label is not built here.
		bool IsUseOwnName;

		// The bodies this type leaves when it dies; empty means the shared [General] list.
		TypeList<AnimTypeClass const *> DeadBodies;

		// A non-empty list replaces the death sequence: the entry at the warhead's InfantryDeath
		// index plays, or entry 0 when that index falls outside the list, and the soldier is removed.
		TypeList<AnimTypeClass const *> DeathAnims;

		/*
		 * If this infantry type shrugs off webbing weapons, then this flag will be true.
		 * Everyone else is snared in place and struggles for as long as the warhead specifies.
		 */
		bool IsWebImmune;

		// Whether this soldier cloaks itself only while deployed (Ares Cloakable.Deployed); a cloak generator still covers it.
		bool IsCloakableDeployed;

		// The infantry type a soldier of this type becomes on a Convert type team script line, or NULL for none (Ares Convert.Script).
		InfantryTypeClass const * ConvertScript;

		/*
		**	This is the explicit infantry type class constructor.
		*/
		InfantryTypeClass(char const * ininame = NULL);
		virtual ~InfantryTypeClass() override;

		virtual ClassID Class_ID(void) const override;

		virtual void Serialize(SaveStreamClass & stream) override;
		virtual void Post_Load(void) override;

		virtual RTTIType Fetch_RTTI(void) const override;
		virtual void Compute_CRC(CRCEngine & crc) const override;
		virtual int Fetch_Heap_ID(void) const override;

		static InfantryType From_Name(char const * name);
		// The sequence with the art name (Ready, Walk and so on), or DO_NOTHING for an unknown name.
		static DoType Sequence_From_Name(char const * name);
		static char const * Sequence_Name(DoType sequence);
		static void Init(TheaterType ) {};
		static InfantryTypeClass * Find_Or_Make(char const * name);

		void Read_Sequence_INI(void);
		virtual bool Read_INI(CCINIClass const & ini) override;
		virtual Coord const Coord_Fixup(Coord const & coord) const override;
		virtual Point3D Lepton_Dimensions(void) const override;
		virtual bool Create_And_Place(Cell const & cell, HouseClass * house = NULL) const override;
		virtual ObjectClass * Create_One_Of(HouseClass * house) const override;
		virtual Cell const * Occupy_List(bool placement=false) const override;
		virtual int Repair_Cost(void) const override;
		virtual int Repair_Step(void) const override;
};
