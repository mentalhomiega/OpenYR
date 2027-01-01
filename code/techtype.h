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

#include <climits>
#include <string>
#include <vector>

class ShapeSet;

#include "_weapon.h"
#include "attacheffect.h"
#include "attackmove.h"
#include "autodeath.h"
#include "boxed.h"
#include "burstmountings.h"
#include "flyingtext.h"
#include "effecttype.h"
#include "classids.h"
#include "forceweapon.h"
#include "interceptor.h"
#include "lasertrail.h"
#include "interfacekeys.h"
#include "objectdisplay.h"
#include "phobosdraw.h"
#include "passengerdeletion.h"
#include "phobosinsignia.h"
#include "objtype.h"
#include "typelist.h"
#include "unitkeys.h"
#include "warheadkeys.h"

#include <optional>

#include "category.hh"
#include "mission.hh"
#include "mph.hh"
#include "mzone.hh"
#include "pip.hh"
#include "speed.hh"

class VoxelAnimTypeClass;
class UnitTypeClass;
struct PhobosTechnoKeys;
class ParticleSystemTypeClass;
class AnimTypeClass;
class WeaponTypeClass;
class WarheadTypeClass;
class AircraftTypeClass;
class InfantryTypeClass;

/***************************************************************************
**	This class is the common data for all objects that can be owned, produced,
**	or delivered as reinforcements. These are objects that typically contain
**	crews and weapons -- the fighting objects of the game.
*/
// The VHPScan= settings, which change how a scan weighs a target by its estimated health.
enum VHPScanType {
	VHP_SCAN_NONE,		// The scan ignores estimated health.
	VHP_SCAN_NORMAL,	// The scan doubles a target at half strength or less, and halves one whose estimate is spent.
	VHP_SCAN_STRONG		// The scan skips a target whose estimate is spent.
};

class TechnoTypeClass : public ObjectTypeClass
{
		typedef ObjectTypeClass BASECLASS;

	public:

		// A type carries up to 127 weapons and turrets, the most Ares allows for TurretCount, each weapon
		// with an elite counterpart, and a gattling type up to six stages.
		enum {
			WEAPON_SLOT_COUNT = 127,
			WEAPON_STAGE_COUNT = 6
		};

		/*
		 * This is the fraction of its own toughness that an object of this type does as damage
		 * to its surroundings when destroyed, so a heavier object makes a bigger mess.
		 */
		float CollateralDamageCoefficient;

		/// Unused
		float Unused1;

		/*
		 * This is the number of game frames that each step of this object's walk cycle holds
		 * for. It is what paces the TotalFramesWalked counter the animations are indexed from.
		 */
		int WalkRate;

		// A non-zero IdleRate makes a stopped unit step its walk animation once every IdleRate frames.
		int IdleRate;

		// AirRate (Ares): above 0, an object off the ground steps its animation once every AirRate frames, in place of WalkRate and IdleRate.
		int AirRate;

		// RadarJamRadius (Ares): the cells around this object within which it jams the radar and spy satellite structures of houses
		// that are not allied with its owner.
		int RadarJamRadius;
		static bool RadarJammersExist;
		// The frames between two checks for jammers (Radar_Jam_Interval), or 0 until the types are read.
		static int RadarJamInterval;
		// Whether any type has been read with Interceptor=yes; such an object can hold a projectile as its target.
		static bool InterceptorsExist;

		// A PipsDrawForAll=yes object shows its pips to every player, not only its owner's allies.
		bool IsPipsDrawForAll;

		/*
		 * These are the abilities an object of this type gains as its crew is promoted. A
		 * veteran has the veteran set; an elite has both, so nothing is lost on promotion.
		 */
		AbilityFlagsType VeteranAbilities;
		AbilityFlagsType EliteAbilities;

		/*
		 * This is the extra threat an object of this type poses regardless of its weapons. It
		 * makes a target worth shooting that its firepower alone would not justify.
		 */
		double SpecialThreatValue;

		/*
		 * These are the weights an object of this type scores a candidate target by -- the
		 * harm each side's weapon would do to the other, the target's special threat and
		 * remaining health, and how far out of range the shot would be. A house without a
		 * threat rating node uses the cruder Dumb equivalents from the rules instead.
		 */
		double MyEffectivenessCoefficient;
		double TargetEffectivenessCoefficient;
		double TargetSpecialThreatCoefficient;
		double TargetStrengthCoefficient;
		double TargetDistanceCoefficient;

		/*
		 * This specifies how strongly the path finder steers an object of this type clear of
		 * dangerous ground. Zero ignores threat entirely; larger values buy a wider detour.
		 */
		double ThreatAvoidanceCoefficient;

		/*
		 * This is how far short of its destination an object of this type begins slowing
		 * down, expressed in leptons. An aircraft also judges when to begin its descent by it.
		 */
		int SlowdownDistance;

		/*
		 * These control how quickly an object of this type gets under way and how quickly it
		 * brakes as it nears its destination. Only a type flagged IsAccelerates uses them.
		 */
		double DeaccelerationFactor;
		double AccelerationFactor;

		/*
		 * This is the number of game frames that each stage of the cloaking fade holds for. A
		 * larger value makes the object shimmer into and out of view more slowly.
		 */
		int CloakingSpeed;

		/*
		 * These are the voxel debris types this object throws off as it dies, and the most of
		 * each that may appear. They are drawn from in order until MaxDebris is used up.
		 */
		TypeList<VoxelAnimTypeClass const *> DebrisTypes;
		TypeList<int> DebrisMaximums;

		/*
		 * Flat debris animations this object throws off as it dies, picked at random.
		 */
		TypeList<AnimTypeClass const *> DebrisAnims;

		// One of these animations, picked at random, plays where a structure or vehicle of this type is destroyed.
		TypeList<AnimTypeClass const *> DestroyAnim;

		/*
		 * This is the class ID of the locomotion object that moves an object of this type
		 * about. It is what decides whether the object drives, walks, hovers, flies or
		 * tunnels, and an instance of it is created for every object as it is unlimboed.
		 */
		ClassID Locomotor;

		/*
		 * These are the half extents of this object's voxel model, measured off the artwork
		 * as it is loaded. The tilting locomotors swing the model about them so that a
		 * vehicle appears to pivot on the ground it rests on rather than about its center.
		 */
		double VoxelCenterY;
		double VoxelCenterX;

		/*
		 * This is how strongly this object resists being rocked about, used as a divisor of
		 * the force applied. A heavy object also cracks and breaks the ice it drives over.
		 */
		double Weight;

		/// Unused
		double PhysicalSize;

		/*
		 * This is the mission an object of this type takes up when it arrives with no orders
		 * of its own. Harvesting vehicles begin harvesting; everything else begins hunting.
		 */
		MissionType InitialMission;

		/*
		 * These describe the attitude a flying object of this type strikes in the air. It
		 * banks by the roll angle as it turns and drops its nose by the pitch angle, but
		 * only while travelling faster than the pitch speed. Both angles are in radians.
		 */
		double RollAngle;
		double PitchSpeed;
		double PitchAngle;

		/*
		 * This is the number of objects of this type that one house may have at a time. A
		 * positive limit counts what the house currently owns; a negative one counts every
		 * such object it has ever built, so that limit can never be recovered by losing one.
		 */
		int BuildLimit;

		/*
		 * This is the tactical role this object is classified as -- soldier, artillery,
		 * transport, and so on. The computer's general tallies its forces by category to
		 * judge what it is short of.
		 */
		CategoryType Category;

		/// Unused
		int Unused2;

		/*
		 * This is how long this object's door takes to swing fully open or shut, expressed in
		 * game minutes. It paces a factory door as a newly built unit files out, a gate as it
		 * raises and lowers, and a transport's door as it takes on or discharges passengers.
		 */
		double DeployTime;

		/*
		 * This is the barrel elevation this object's turret rests at when it has no target
		 * to aim at, expressed as a Dir256 angle. It is also the pitch fallen back on when
		 * no ballistic arc will reach the target.
		 */
		int FireAngle;

		/*
		 * This specifies what the row of pips drawn over this object measures -- ammunition,
		 * tiberium load, passengers, or charge. If PIPSCALE_NONE, then no pips are drawn.
		 */
		PipScaleType PipScale;

		/*
		 * The number of pips in this type's row, if set. Unset, each pip scale has its own length.
		 */
		std::optional<int> MaxPips;

		/*
		 * These are the building types this object docks with for service, listed in order of
		 * preference. An aircraft rearms at one, and a harvester unloads its tiberium at one.
		 */
		TypeList<BuildingTypeClass const *> Dock;

		/*
		 * These name this object's counterpart on the other side of a deploy -- a vehicle
		 * becomes the building it deploys into, and a building becomes the vehicle it
		 * undeploys into. The mobile construction vehicle is the canonical pair.
		 */
		BuildingTypeClass *DeploysInto;
		UnitTypeClass *UndeploysInto;

		/*
		 * The vehicle type this one is drawn as while it stands at a dock handing its load
		 * over. It overrides the single UnloadingHarvester the rules name for every harvester.
		 */
		UnitTypeClass const * UnloadingClass;

		/*
		 * These are the voice responses this object gives, one list per occasion. The
		 * response is picked at random from the applicable list, so a type given several
		 * alternatives will not repeat itself.
		 */
		TypeList<int> VoiceSelect;
		// Played instead of VoiceSelect while the object is a slave of a Slave Miner (TechnoClass::VoiceSelect, 0x708EB0).
		TypeList<int> VoiceSelectEnslaved;
		// Played instead of VoiceSelect while the object is shut down (TechnoClass::VoiceSelect, 0x708EB0).
		TypeList<int> VoiceSelectDeactivated;
		TypeList<int> VoiceMove;
		TypeList<int> VoiceAttack;
		TypeList<int> VoiceDie;

		// The responses picked at random for an order other than move, attack, harvest, enter, capture or deploy.
		TypeList<int> VoiceSpecialAttack;

		// The sounds, one picked at random, played where the object is destroyed (TechnoTypeClass::DieSound).
		TypeList<int> DieSound;

		// The sounds, one picked at random, played while the object moves (TechnoTypeClass::MoveSound).
		TypeList<int> MoveSound;
		TypeList<int> VoiceFeedback;	/// Given when the object is first badly hurt.

		/*
		 * These are the two auxiliary sounds this object type owns. What each one means is
		 * left to the object -- a building plays them as it deploys and undeploys, and an
		 * aircraft as it takes off and lands.
		 */
		VocType AuxSound1;
		VocType AuxSound2;

		/*
		**	This specifies the zone that an object of this type should recognize. Zones
		**	of this type or lower will be considered "possible to travel to".
		*/
		MZoneType MZone;

		/*
		**	When determining threat, the range can be overridden to be the value
		**	specified here. Otherwise, the range for enemy scan is equal to the
		**	longest weapon range the object has. If the value is zero, then the
		**	weapon range is used.
		*/
		LEPTON ThreatRange;

		/*
		 * This is the greatest number of pieces of debris this object may throw off as it is
		 * destroyed. If zero, then it leaves no debris behind at all.
		 */
		int MaxDebris;

		/*
		 * The least debris this object throws off as it is destroyed, when MaxDebris allows any.
		 */
		int MinDebris;

		/*
		 * Moves the selection border and health bar of a unit or infantry up or down, in pixels;
		 * positive values move them down.
		 */
		int PixelSelectionBracketDelta;

		// Which member leads a team: the highest rating among those ready to act.
		int LeadershipRating;

		// An organic vehicle is killed by the Iron Curtain instead of being protected.
		bool IsOrganic;

		// A DamageSelf object is caught in the blasts of its own weapons.
		bool IsDamageSelf;

		// The psychic dominator cannot take over an ImmuneToPsionics or BalloonHover object.
		bool IsImmuneToPsionics;

		// Whether Psychedelic=yes warheads cannot drive an object of this type berserk, when set; unset follows
		// ImmuneToPsionics and the PSIONICSIMMUNE ability (Ares ImmuneToBerserk).
		bool IsImmuneToBerserkSet;
		bool IsImmuneToBerserk;

		// The reload time multiplier while berserk, or below 0 for [CombatDamage] BerserkROFMultiplier (Ares Berserk.ROFMultiplier).
		double BerserkROFMultiplier;

		// Does a berzerk object refuse to fire at objects of this type?
		bool IsBerserkFriendly;

		// Is this type spared PsychicDamage warheads, or Poison warheads?
		bool IsImmuneToPsionicWeapons;
		bool IsImmuneToPoison;

		// Does an idle object of this type pick targets on its own, and does it fire back when hit?
		bool IsCanPassiveAquire;
		bool IsCanRetaliate;

		// Does a grounded jumpjet of this type take off when it has something to attack? (Rules key HoverAttack.)
		bool IsHoverAttack;

		// Does this type fly on a jump jet? (Rules key JumpJet.) A moving jumpjet's shot is not inaccurate.
		bool IsJumpJet;

		// Read from the rules key TiltCrashJumpjet; nothing in this engine uses it yet.
		bool IsTiltCrashJumpjet;

		// How a scan by this type weighs targets by their estimated health. (Rules key VHPScan.)
		int VHPScan;

		// Does a moving or harvesting object of this type shoot at targets that come into range?
		bool IsOpportunityFire;

		// Can a temporal weapon warp an object of this type?
		bool IsWarpable;

		// Is this object spared radiation damage?
		bool IsImmuneToRadiation;

		// An ImmuneToAbduction type (Ares) is never taken aboard by an Abductor weapon, which damages it as any other weapon does.
		bool IsImmuneToAbduction;

		// ImmuneToCrit (Phobos): Crit.* critical hits never land on the type.
		bool IsImmuneToCrit;
		// VeteranCritChance (Phobos): the critical hit chance multiplier with the CRITCHANCE ability; unset follows [General].
		std::optional<double> VeteranCritChance;

		// Does any weapon slot of the type, elite ones included, hold an Abductor weapon?
		bool Sinks_When_Destroyed(void) const;
		std::optional<double> Crush_Slowdown(void) const;
		bool Skips_Crush_Slowdown(void) const;
		bool Has_Abductor_Weapon(void) const;

		// ProtectedDriver and ProtectedDriver.MinHealth (Ares): a KillDriver hit takes the driver only while the vehicle's
		// health ratio is at or below the minimum, which is 0 for a protected driver and 1 otherwise unless the rules set it.
		bool IsProtectedDriver;
		double ProtectedDriverMinHealth;

		// IronCurtain.Modifier (Ares): the multiplier on the length of an Iron Curtain put on an object of this type. At 0 the
		// object is immune to it.
		double IronCurtainModifier;

		// ForceShield.Modifier (Ares): the multiplier on the length of a Force Shield put on an object of this type. At 0 or
		// less the object cannot be shielded.
		double ForceShieldModifier;
		// Is this a gap generator? (Rules key GapGenerator.) Every type reads it; only a building shrouds the map.
		bool IsGapGenerator;

		// How far a gap generator of this type shrouds the map, in cells.
		int GapRadiusInCells;

		// A gap generator charged by its owner covers this many cells instead; 0 leaves it uncharged-only (TechnoTypeClass::SuperGapRadiusInCells).
		int SuperGapRadiusInCells;

		// Does this object fire DeployFireWeapon while deployed? (Rules key DeployFire.)
		bool IsDeployFire;

		// The weapon slot an object with DeployFire fires while deployed. (Rules key DeployFireWeapon.)
		int DeployFireWeapon;

		// Does this object land before it deploys? (Rules key DeployToLand.) A flying object of any type also steps its walk counter every frame (FootClass::Update, 0x4DA530).
		bool IsDeployToLand;

		// Does this object hide as terrain while it stands still? (Rules key DisguiseWhenStill.) Only a vehicle does.
		bool IsDisguiseWhenStill;

		// Is this a slave? (Rules key Slaved.) Only an infantryman with a SlaveOwner uses it.
		bool IsSlaved;

		// Frames a deployed object stays deployed before it packs up, or a negative value to leave it to orders. (Rules key UndeployDelay.) Only soldiers use it.
		int UndeployDelay;

		// How near an Ivan bomb must be for this object to show it to its owner, in cells.
		int BombSight;

		// The weapon an exploding object of this type sets off as it dies, and the share of that weapon's Damage it does.
		WeaponTypeClass * DeathWeapon;
		double DeathWeaponDamageModifier;

		// CrushDamage.Rookie, .Veteran and .Elite (Ares): damage a vehicle that crushes an object of this type takes, by the
		// crushed object's rank, through CrushDamageWarhead or the rules' C4Warhead when that is NULL.
		int CrushDamage[3];
		WarheadTypeClass const * CrushDamageWarhead;

		// The ammunition a new object of this type starts with, or -1 to start full.
		int InitialAmmo;

		int Initial_Ammo(void) const { return(InitialAmmo == -1 ? MaxAmmo : InitialAmmo); }

		// Whether an object of this type can take an attack-move order: it needs a primary weapon, unless AttackMove.IgnoreWeaponCheck=yes, and no PreventAttackMove=yes.
		virtual bool Can_Attack_Move(void) const;

		/*
		 * Parasites: can one get into this object, how much damage to its victim from others it
		 * shrugs off, and is it selected again after a weapon with LimboLaunch takes it off the map?
		 */
		bool IsParasiteable;
		int SuppressionThreshold;
		bool IsReselectIfLimboed;

		// Rules key RejoinTeamIfLimboed: a LimboLaunch shot at an infantryman saves the firer's team, which the firer is added back to on unlimbo (TechnoClass::OldTeam).
		bool IsRejoinTeamIfLimboed;

		// Can a disguise warhead fired by this object disguise it?
		bool IsCanDisguise;

		// Is a CanDisguise object of this type always disguised as its side's default soldier?
		bool IsPermaDisguise;
		bool IsBalloonHover;

		// How far above the object's center a mind control ring is drawn, in leptons.
		int MindControlRingOffset;

		// Played where this object is freed from mind control; VOC_NONE uses the rules' sound.
		VocType MindClearedSound;

		// How far above the object a mind control link line ends, in leptons.
		int LeptonMindControlOffset;

		// Phobos mind control keys. For a controller: MindControlRangeLimit, in cells, frees a unit farther away when
		// above 0; MindControl.IgnoreSize, MindControlLink.VisibleToHouse and MultiMindControl.ReleaseVictim are -1
		// for the [General] value. For a unit taken: MindControlSize, the control slots it fills.
		double MindControlRangeLimit;
		int MindControlIgnoreSize;
		int MindControlLinkVisibleToHouse;
		int MultiMindControlReleaseVictim;
		int MindControlSize;

		/*
		 * A teleporter survives the chronosphere even when organic. A teleporting vehicle
		 * also drives wherever it is sent, carrying its own locomotor, except onto the dock
		 * of the refinery it is talking to, which it reaches with that locomotor.
		 */
		bool IsTeleporter;

		// Whether the Chronosphere moves this object (Ares Chronoshift.Allow).
		bool IsChronoshiftAllowed;

		// Whether a unit the Chronosphere sets down on this object destroys it; when not, the arriving unit is destroyed (Ares Chronoshift.Crushable).
		bool IsChronoshiftCrushable;

		// Whether destroying an enemy pays this object's owner the victim's bounty (Ares Bounty).
		bool IsBounty;

		// Whether the bounty this object earns is shown where its victim died: 1, 0, or -1 to follow BountyDisplay (Ares Bounty.Display).
		signed char BountyDisplay;

		// The credits paid for destroying this object as a rookie, veteran and elite (Ares Bounty.Value and its rank variants).
		int BountyValue[3];

		// The rank insignia (Ares and Phobos Insignia keys), and those for its passengers and weapons (Phobos).
		InsigniaSet Insignia;
		InsigniaStates InsigniaByState;

		// Whether players not allied with the owner see the insignia: 1, 0, or -1 to follow EnemyInsignia (Insignia.ShowEnemy).
		signed char InsigniaShowEnemy;

		// Whether a vehicle thief may take this vehicle (Ares VehicleThief.Allowed).
		bool IsVehicleThiefAllowed;

		// Whether a CanDrive soldier may take this vehicle over (Ares CanBeDriven).
		bool IsCanBeDriven;

		// Whether a sensor array that detects this type raises its EVA line and radar event (Ares SensorArray.Warn).
		bool IsSensorWarn;

		// The build time factor per extra factory, or below 0 for [General] MultipleFactory (Ares BuildTime.MultipleFactory).
		double BuildTimeMultipleFactory;

		// Minutes to build 1000 credits' worth, or below 0 for [General] BuildSpeed (Ares BuildTime.Speed).
		double BuildTimeSpeed;

		// The credits the build time is worked out from, or below 0 for Cost (Ares BuildTime.Cost).
		int BuildTimeCost;

		// The low power limits on this type's production, or below 0 for the [General] value (Ares BuildTime.LowPowerPenalty, BuildTime.MinLowPower, BuildTime.MaxLowPower).
		double BuildTimeLowPowerPenalty;
		double BuildTimeMinLowPower;
		double BuildTimeMaxLowPower;

		// Whether a destroyed aircraft falls and crashes; when not, it is destroyed where it flies (Ares Crashable).
		bool IsCrashable;

		// The sounds played on promotion to veteran and elite, or VOC_NONE for the [AudioVisual] ones (Ares Promote.*Sound).
		VocType PromoteVeteranSound;
		VocType PromoteEliteSound;

		// VoiceAirstrikeAttack (Ares): the sound played when an airstrike this designator or aircraft type takes part in is called.
		bool IsVoiceAirstrikeAttackSet;
		VocType VoiceAirstrikeAttack;

		// Unsellable on a vehicle or aircraft type (Ares): 1 when it cannot be sold at UnitSell docks, 0 when it can, and
		// -1 to follow [General] UnitsUnsellable. Each kind's own reader fills it.
		int UnsellableAtDock;

		// VoiceAirstrikeAbort (Ares): the sound played to the owner when this designator is lost while its strike is out.
		bool IsVoiceAirstrikeAbortSet;
		VocType VoiceAirstrikeAbort;

		// The frames an object flashes on promotion to veteran and elite, or below zero for the [AudioVisual] VeteranFlashTimer and
		// EliteFlashTimer (Ares Promote.VeteranFlash and Promote.EliteFlash).
		int PromoteVeteranFlash;
		int PromoteEliteFlash;

		// The type of the same kind an infantryman, vehicle or aircraft becomes on promotion to veteran and to elite, or
		// NULL to stay (Ares Promote.VeteranType and Promote.EliteType). Each kind's own reader fills these.
		TechnoTypeClass const * PromoteVeteranType;
		TechnoTypeClass const * PromoteEliteType;

		// The experience added after such a change, in ranks: -1.0 takes one back (Ares Promote.*Experience).
		double PromoteVeteranExperience;
		double PromoteEliteExperience;

		// Whether every Trainable passenger takes this transport's rank whenever that rank changes (Ares Promote.IncludePassengers).
		bool IsPromoteIncludePassengers;

		// Whether the health bar is left undrawn (Phobos HealthBar.Hide).
		bool IsHealthBarHidden;

		// The multiplier on how long an EM pulse stuns this object (Ares EMP.Modifier).
		double EMPModifier;

		// How much of the factory plants' price bonus this type gets: 1.0 all of it, 0.0 none (Ares FactoryPlant.Multiplier).
		double FactoryPlantMultiplier;

		/*
		 * The longest stun the object survives: above a positive value an EM pulse destroys it, above
		 * the size of a negative value only while it is in the air, and 0 never (Ares EMP.Threshold,
		 * where yes is 1 and inair is -1).
		 */
		int EMPThreshold;

		// The effect this object attaches to itself (Ares AttachEffect).
		AttachEffectTypeClass AttachEffect;

		// The AutoDeath.* keys (Phobos).
		AutoDeathRules AutoDeath;

		// The Interceptor.* keys (Phobos).
		InterceptorRules Interceptor;

		// The ForceWeapon.* and ForceAAWeapon.* keys (Phobos).
		ForceWeaponRules ForceWeapon;

		// The PassengerDeletion.* keys (Phobos).
		PassengerDeletionRules PassengerDeletion;

		// The AttackMove.* keys and the attack-move targeting delays (Phobos).
		AttackMoveRules AttackMove;

		// The DrainMoneyDisplay keys (Phobos): the credit text over a drainer and, with OnTarget, over the drained structure.
		// The switches are 1 or 0 when set and -1 for the [AudioVisual] value.
		FlyingMoneyKeys DrainMoneyDisplay;
		int DrainMoneyDisplayOnTarget = -1;
		int DrainMoneyDisplayOnTargetUseDisplayIncome = -1;

		// The AttachEffect.AttachTypes effects this object keeps on itself (Phobos), with their durations and delays.
		EffectAttachRules EffectAttach;

		// RevengeWeapon (Phobos): the weapon set off on the object that destroys this one, when RevengeWeapon.AffectsHouse
		// allows that object's owner.
		WeaponTypeClass * RevengeWeapon = nullptr;
		unsigned RevengeWeaponHouses = PhobosRules::HOUSE_ALL;

		// Whether grinding this object in a reverse engineering building teaches its type (Ares CanBeReversed).
		bool IsCanBeReversed;

		// The type grinding this object teaches instead of its own, or empty for its own (Ares ReversedAs).
		std::string ReversedAs;

		// The name type select groups this type under, or empty for its own name (Ares GroupAs).
		std::string GroupAs;

		// Whether owning this object keeps a player in a short game: 1, 0, or -1 for the default,
		// which is any building that is not Insignificant (Ares KeepAlive).
		signed char KeepAlive;

		// Whether the object picks allied objects as targets too, and may be ordered to attack them (TechnoTypeClass::AttackFriendlies).
		bool IsAttackFriendlies;

		// Whether the attack cursor shows over allied objects (TechnoTypeClass::AttackCursorOnFriendlies).
		bool IsAttackCursorOnFriendlies;

		// Whether the object guards an area rather than its spot when it falls idle (TechnoTypeClass::DefaultToGuardArea).
		bool IsDefaultToGuardArea;

		// Whether the Select Combatants command picks an object of this type, and whether a structure of it joins a box selection of units.
		bool IsSelectableCombatant;

		// The multiplier on this type's build time (TechnoTypeClass::BuildTimeMultiplier).
		double BuildTimeMultiplier;

		// The infantry type that survives this object for an owner on each place in [Sides], or empty for the side's crew (Ares Survivor.Side).
		std::string SurvivorSide[4];

		// The odds in percent that a survivor of this object is its owner's technician or engineer, or -1 for the stock odds (Ares Crew.TechnicianChance, Crew.EngineerChance).
		int CrewTechnicianChance;
		int CrewEngineerChance;

		// How many pilots try to leave a destroyed vehicle, or -1 for the stock rule (Ares Survivor.Pilots).
		int SurvivorPilots;

		// The odds in percent that a pilot escapes, or a passenger survives, by rank, or -1 for the stock rule (Ares Survivor.*PilotChance and Survivor.*PassengerChance).
		int SurvivorPilotChance[3];
		int SurvivorPassengerChance[3];

		// The animation this object hangs from while it parachutes, or NULL for [AudioVisual] Parachute (Ares Parachute.Anim).
		AnimTypeClass const * ParachuteAnim;

		// The sound played to the owner when a structure of this type is placed, and whether the type sets it; VOC_NONE with the flag set is silent (Ares SlamSound).
		VocType SlamSound;
		bool IsSlamSoundSet;

		// The animations a Tunnel locomotor plays as this object digs in and digs out, or NULL for [AudioVisual] Dig (Ares DigIn, DigOut).
		AnimTypeClass const * DigInAnim;
		AnimTypeClass const * DigOutAnim;

		// The sounds it plays then, and whether the type sets them; VOC_NONE with the flag set is silent (Ares DigInSound, DigOutSound).
		VocType DigInSound;
		VocType DigOutSound;
		bool IsDigInSoundSet;
		bool IsDigOutSoundSet;

		// The radius in cells of the ring drawn around this object while it is selected or placed (Ares RadialIndicatorRadius):
		// 0 while the key is not set, and RADIAL_INDICATOR_NONE where it asks for no ring.
		static constexpr double RADIAL_INDICATOR_NONE = -1.0;
		double RadialIndicatorRadius;

		// The vehicle type this object is drawn as while it is on water, or NULL (Ares WaterImage).
		UnitTypeClass const * WaterImage;

		// Whether a cloning vat copies this soldier (Ares Cloneable).
		bool IsCloneable;

		// The structures that each release a free copy of this object when a factory releases it; when set, cloning vats and
		// CloningFacility structures do not copy it (Ares ClonedAt).
		TypeList<BuildingTypeClass const *> ClonedAt;
		// ClonedAs (Ares): the type a cloning structure releases in place of this one, NULL for this type.
		TechnoTypeClass const * ClonedAs;

		// The countries whose factories may, and may not, build this type; empty for any (Ares FactoryOwners, FactoryOwners.Forbidden).
		std::vector<std::string> FactoryOwners;
		std::vector<std::string> FactoryOwnersForbidden;

		// The cursors shown for this type, as names of stock cursors or [MouseCursors] entries, or empty for the stock cursor (Ares Cursor.Move, Cursor.NoMove, Cursor.Deploy, Cursor.NoDeploy, Cursor.Enter, Cursor.NoEnter).
		std::string CursorMove;
		std::string CursorNoMove;
		std::string CursorDeploy;
		std::string CursorNoDeploy;
		std::string CursorEnter;
		std::string CursorNoEnter;

		// The sounds played as this object cloaks and decloaks, each with whether the type sets it; VOC_NONE with the flag set is silent (Ares CloakSound, DecloakSound).
		VocType CloakSound;
		VocType DecloakSound;
		bool IsCloakSoundSet;
		bool IsDecloakSoundSet;

		// How many stages this object passes through as it cloaks and decloaks, or 0 for [General] CloakingStages (Ares Cloakable.Stages).
		int CloakStages;

		// Whether an object on the guard mission picks targets on its own, and whether a cloakable one does (Ares CanPassiveAquire.Guard, CanPassiveAquire.Cloak).
		bool IsCanPassiveAquireGuard;
		bool IsCanPassiveAquireCloak;

		// Whether the player's orders cannot name this object's targets (Ares NoManualFire).
		bool IsNoManualFire;

		// Whether a gattling weapon that finishes its last stage starts again at the first (Ares Gattling.Cycle).
		bool IsGattlingCycle;

		// The EVA event announced when the owner's object of this type is promoted to veteran and to elite, or empty for EVA_UnitPromoted (Ares EVA.VeteranPromoted, EVA.ElitePromoted).
		std::string EvaPromoted[2];

		// The EVA event announced when an object of this type is lost, and whether the type names one; "none" is silent (Ares EVA.Lost).
		std::string EvaLost;
		bool IsEvaLostSet;

		// The group type select matches: GroupAs, or the type's own name, upper case.
		std::string Select_Group(void) const;

		void Load_Insignia_Shapes(void);

		// Played where the chronosphere picks this object up and sets it down; VOC_NONE uses the rules' sounds.
		VocType ChronoInSound;
		VocType ChronoOutSound;

		// Played where an object of this type is when it is built, when a passenger boards it and when one leaves it.
		VocType CreateSound;
		VocType EnterTransportSound;
		VocType LeaveTransportSound;

		// Read from the object's section, but nothing plays it: a bio reactor plays the rules' LeaveBioReactorSound.
		VocType LeaveBioReactorSound;

		// What a unit of this type says when the player orders it into something, to capture something, or to harvest.
		VocType VoiceEnter;

		// The voice that answers a deploy order, and the one a dug-in soldier answers it with.
		VocType VoiceDeploy;

		// Played while the object's turret turns.
		VocType TurretRotateSound;

		// A ResourceGatherer collects ore; a ResourceDestination takes it in. A structure that is both
		// is not a target for an Airstrike weapon.
		bool IsResourceGatherer;
		bool IsResourceDestination;
		VocType VoiceUndeploy;
		VocType VoiceCapture;
		VocType VoiceHarvest;

		// Played where a destroyed aircraft or jumpjet of this type hits the ground or the water.
		VocType ImpactLandSound;
		VocType ImpactWaterSound;

		// Played where an object of this type takes a hit that does not change its condition.
		VocType DamageSound;

		// A Natural object never fires at an Unnatural one.
		// Played instead of VoiceAttack when an attack order will use the primary or secondary weapon, by veterancy.
		VocType VoicePrimaryWeaponAttack;
		VocType VoicePrimaryEliteWeaponAttack;
		VocType VoiceSecondaryWeaponAttack;
		VocType VoiceSecondaryEliteWeaponAttack;

		bool IsNatural;
		bool IsUnnatural;

		// A CloseRange object closes to melee distance: an infantryman steps to the sub-cell nearest its target, and the
		// object accepts a spot within 1.2 cells of the target when its weapon cannot reach from there (TechnoTypeClass::CloseRange).
		bool IsCloseRange;

		// An Underwater object is a submerged target for NavalTargeting=1.
		bool IsUnderwater;

		// Which weapon the object uses against targets on water (0 to 7) and on land (0, 1 can't fire, 2 secondary).
		int NavalTargeting;
		int LandTargeting;

		// The aircraft a Spawner weapon launches, how many the object carries, the frames to
		// replace a lost one and to rearm a returned one.
		AircraftTypeClass * Spawns;
		int SpawnsNumber;
		int SpawnRegenRate;
		int SpawnReloadRate;

		// Where the second of a pair of spawned missiles leaves, relative to the object's center.
		TPoint3D<int> SecondSpawnOffset;

		// The art's LaserTrail0, LaserTrail1 and later entries (Phobos): the laser trails an object of this type draws.
		std::vector<LaserTrailMount> LaserTrails;

		// The object is launched by a spawner; a MissileSpawn one flies as a missile and is spent on impact.
		bool IsSpawned;
		bool IsMissileSpawn;

		// A DrainWeapon can drain this object.
		bool IsDrainable;

		// Drain.Local and Drain.Amount (Ares): when the drainer or the drained power plant sets Drain.Local, the drain takes only
		// that plant's power, limited by each one's Drain.Amount (above zero a most, below zero a least), from the owner's total.
		bool IsDrainLocal;
		int DrainAmount;

		// The slaves an Enslaves object keeps, the frames to replace a lost one and to rest one that has unloaded.
		InfantryTypeClass * Enslaves;
		int SlavesNumber;
		int SlaveRegenRate;
		int SlaveReloadRate;

		// A Bunkerable object may enter a Bunker structure.
		bool IsBunkerable;

		// BunkerableAnyway (Phobos): a Bunkerable vehicle needs no turret or weapon and may hover.
		bool IsBunkerableAnyway = false;

		// EngineerRepairAmount (Phobos), on the engineer or the structure it repairs: the strength restored, or below zero the
		// percentage of the full strength. 0 restores everything.
		int EngineerRepairAmount = 0;

		// The keys that Phobos adds for objects of every kind (phobostechno.h).
		Boxed<PhobosTechnoKeys> TechnoKeys;
		ObjectDisplayKeys Display;
		TechnoDrawKeys DrawKeys;
		TechnoDrawArtKeys DrawArt;
		TechnoInterfaceKeys InterfaceKeys;
		WarheadVictimKeys WarheadVictim;
		DebrisKeys Debris;
		UnitKeys Unit;

		// A DistributedFire object spreads its shots across the targets around it.
		bool IsDistributedFire;

		// A CanApproachTarget=no object does not move toward a target out of its weapons' reach.
		bool IsCanApproachTarget;

		// A CanRecalcApproachTarget=no object keeps the spot it chose to fire from even when its target moves far from it.
		bool IsCanRecalcApproachTarget;

		// A StupidHunt=yes object skips the target scan of its hunt mission and, when a computer player owns it in a campaign game (GAME_NORMAL), walks to its house's starting cell instead.
		bool IsStupidHunt;

		// A mobile Sensors=yes object reveals its owner the cloaked objects within this many cells.
		int SensorsSight;

		// A PoweredUnit object shuts down while its owner has no working structure whose PowersUnit names its type.
		bool IsPoweredUnit;

		// Played where a PoweredUnit object starts up again and where it shuts down.
		VocType ActivateSound;
		VocType DeactivateSound;
		UnitTypeClass * PowersUnit;

		// A vehicle with PoweredBy (Ares) shuts down while its owner has no working structure of these types.
		TypeList<BuildingTypeClass const *> PoweredBy;

		// An object with an Operator (Ares) shuts down until a passenger of one of these types is aboard, or any
		// passenger when IsOperatorAny (Operator=_ANY_) is set.
		TypeList<TechnoTypeClass const *> Operators;
		bool IsOperatorAny;
		bool Needs_Operator(void) const {return(IsOperatorAny || Operators.Count() > 0);}

		// Played as the object starts to crash, the voice only for the player's own.
		VocType CrashingSound;
		VocType VoiceCrashing;

		// Played as the object starts to sink.
		VocType SinkingSound;
		VocType VoiceSinking;

		// How a jumpjet of this type flies; unset values come from [JumpjetControls].
		bool IsJumpjetDataSet;
		int JumpjetTurnRate;
		int JumpjetSpeed;
		double JumpjetClimb;
		// How far below a bridge deck, in leptons, a jumpjet of this type may be and still stand on it.
		double JumpjetCrash;
		int JumpjetHeight;
		double JumpjetAccel;
		double JumpjetWobbles;
		int JumpjetDeviation;
		bool IsJumpjetNoWobbles;

		// The structure's surroundings are revealed to every player when it is placed.
		bool IsRevealToAll;

		// An Airstrike warhead weapon calls this many planes of this type, and the next call waits this many frames;
		// the Elite values apply while the caller is elite.
		int AirstrikeTeam;
		int EliteAirstrikeTeam;
		AircraftTypeClass * AirstrikeTeamType;
		AircraftTypeClass * EliteAirstrikeTeamType;
		int AirstrikeRechargeTime;
		int EliteAirstrikeRechargeTime;

		/*
		 * A type with at least one turret reads its weapons from WeaponCount numbered entries
		 * instead of Primary and Secondary.
		 */
		int TurretCount;
		int WeaponCount;

		// ClearAllWeapons=yes drops the primary and secondary weapons, elite included, after the weapon keys are read.
		bool IsClearAllWeapons;

		// MobileFire=no stops a unit with a destination from firing and quarters its firing delay when it halts.
		bool IsMobileFire;

		// PreventAttackMove=yes stops a move or attack order from becoming an attack-move (see Can_Attack_Move).
		bool IsPreventAttackMove;

		/*
		 * A gattling type fires the weapon pair for its current stage. Firing raises its spin by
		 * RateUp a frame and idling lowers it by RateDown; the spin moves it up a stage on
		 * reaching that stage's threshold and down a stage on falling below the one before.
		 */
		bool IsGattling;

		// A charge turret (such as the Prism Tank) shows the turret matching how much of its rearm is left.
		bool IsChargeTurret;

		// PassengerTurret (Ares): a multi-turret object shows the turret numbered by its passenger count, the last one when it
		// carries more passengers than it has turrets. Its weapon does not change.
		bool IsPassengerTurret;
		int WeaponStages;
		int WeaponStage[WEAPON_STAGE_COUNT];
		int EliteStage[WEAPON_STAGE_COUNT];
		int RateUp;
		int RateDown;

		/*
		 * A gunner vehicle fires the weapon position its first passenger's IFVMode names, and
		 * shows the turret TurretWeapon maps that position to.
		 */
		bool IsGunner;
		int IFVMode;

		// Extra range, in leptons, against a target in the air (TechnoTypeClass::AirRangeBonus).
		int AirRangeBonus;

		// A homing weapon of this type fires its shots in a 180-degree fan of this many segments (TechnoTypeClass::RadialFireSegments).
		int RadialFireSegments;

		// This open-topped transport's own OpenTopped.RangeBonus, OpenTopped.DamageMultiplier and
		// OpenTopped.WarpDistance; unset, the [CombatDamage] OpenTopped values apply (Phobos).
		std::optional<int> OpenToppedRangeBonus;
		std::optional<double> OpenToppedDamageMultiplier;
		std::optional<int> OpenToppedWarpDistance;

		// What this passenger adds when firing out of any open-topped transport; unset, the
		// [CombatDamage] OpenTransport values apply (Phobos).
		std::optional<int> OpenTransportRangeBonus;
		std::optional<double> OpenTransportDamageMultiplier;
		int TurretWeapon[WEAPON_SLOT_COUNT];

		// The passengers of an open-topped transport fire from inside it; OpenTransportWeapon picks their weapon there.
		bool IsOpenTopped;
		int OpenTransportWeapon;
		// Promote.IncludeSpawns (Phobos): the spawned aircraft take this type's rank when theirs is lower. 1 or 0 when set,
		// -1 for the [General] value.
		int PromoteIncludeSpawns;
		// OpenTopped.IgnoreRangefinding (Phobos): 1 or 0 when set, -1 for the [General] value. With it, an open-topped
		// transport keeps its own weapon range instead of its passengers' shortest.
		int OpenToppedIgnoreRangefinding;
		// OpenTopped.UseTransportRangeModifiers and OpenTopped.CheckTransportDisableWeapons (Phobos): 1 or 0 when set, -1 for
		// the [General] value. With the first, passengers that fire out take the range modifiers of this transport's attached
		// effects in place of their own; with the second, they hold fire while a DisableWeapons effect holds this transport's.
		int OpenToppedUseTransportRangeModifiers;
		int OpenToppedCheckTransportDisableWeapons;

		/*
		**	If this is a transporter object (e.g., hovercraft, chinook, APC), then this
		**	value specifies the total passenger size it may carry at once.
		*/
		int MaxPassengers;

		/*
		 * This is how much room an object of this type takes up as a passenger. The default
		 * of one spends a transport's capacity as a plain head count.
		 */
		int Size;

		/*
		 * This is the largest single passenger this object will carry, whatever room is
		 * left in its hold.
		 */
		int SizeLimit;

		/*
		 * Whether this object carries units as well as infantry.
		 */
		bool IsVehicleTransport;

		/*
		**	Most objects have the ability to reveal the terrain around themselves.
		**	This sight range (expressed in cell distance) is specified here. If
		**	this value is 0, then this unit never reveals terrain. Bullets are
		**	typically of this nature.
		*/
		int SightRange;

		// How far, in cells, this object designates or inhibits a superweapon target (Ares DesignatorRange and InhibitorRange); -1 uses SightRange.
		int DesignatorRange;
		int InhibitorRange;

		/*
		**	This is the credit cost to produce this object (presuming production is
		**	allowed).
		*/
		int Cost;

		// Credits a sale refunds in place of the usual share of the price; 0 keeps the usual refund.
		int Soylent;

		/*
		 * This is the height above ground that an object of this type cruises at, expressed
		 * in leptons. If -1, then the global FlightLevel rule is used instead.
		 */
		int FlightLevel;

		/*
		**	The tech level that this object can be produced at.
		*/
		int Level;

		/*
		**	This specifies the building prerequisites required before an object
		**	of this type can be produced.
		*/
		TypeList<int> Prerequisite;

		// Ares Prerequisite.List1 to Prerequisite.ListN: further lists, any one of which may be met in place of Prerequisite.
		std::vector<TypeList<int>> PrerequisiteLists;

		// Ares Prerequisite.Negative: owning any of these buildings or groups makes the type unbuildable.
		TypeList<int> PrerequisiteNegative;

		// Ares Prerequisite.RequiredTheaters: the theater names the type may be built in; empty allows every theater.
		std::vector<std::string> PrerequisiteTheaters;

		// The kinds of stolen technology a house must have stolen before it can build this type, as indexes from 0 to 31 (Ares Prerequisite.StolenTechs).
		std::vector<int> PrerequisiteStolenTechs;

		// A house that owns one of these buildings skips the Prerequisite, tech level, stolen tech
		// and house checks. The Unbuildable flag and the build limit still apply.
		TypeList<int> PrerequisiteOverride;

		/*
		**	The risk and reward values are used to determine targets and paths
		**	toward targets. When heading toward a target, a path of least
		**	risk will be followed. When picking a target, the object of
		**	greatest reward will be selected. The values assigned are
		**	arbitrary.
		*/
		int Risk;
		int Reward;

		/*
		**	This value indicates the maximum speed that this object can achieve.
		*/
		MPHType MaxSpeed;

		/*
		**	This indicates the speed (locomotion) type for this unit. Through this
		**	value the movement capabilities are deduced.
		*/
		SpeedType Speed;

		/*
		**	This is the maximum number of ammo shots this object can hold. If
		**	this number is -1, then this indicates unlimited ammo.
		*/
		int MaxAmmo;

		/*
		**	Reload= is the number of frames a unit with ammunition takes to regain one shot, and
		**	EmptyReload= replaces it when the unit has none left (-1 keeps Reload=). Each shot the
		**	unit already holds divided by PipWrap= (squared) adds ReloadIncrement= frames more.
		**	PipWrap= also arranges the ammunition pips in columns.
		*/
		int ReloadDelay;
		int EmptyReloadDelay;
		int ReloadIncrement;
		int PipWrap;

		// ReloadAmount and EmptyReloadAmount (Ares): the shots a ground unit regains each time its reload timer runs out,
		// and the number it regains when it holds none. A type that sets no EmptyReloadAmount uses ReloadAmount for both,
		// and an empty unit whose amount is 0 or less never reloads.
		int ReloadAmount;
		int EmptyReloadAmountSetting;
		int Empty_Reload_Amount(void) const { return(EmptyReloadAmountSetting == INT_MIN ? ReloadAmount : EmptyReloadAmountSetting); }

		/*
		**	This is a bit field representing the houses that are allowed to
		**	own (by normal means) this particular object type. This value is
		**	typically used in production contexts. It is possible for a side
		**	to take possession of an object type otherwise not normally allowed.
		**	This event usually occurs as a result of capture.
		*/
		int Ownable;

		/*
		 * If a multiplayer game may include this type in a player's starting force, then this
		 * flag will be true. Eligible types are drawn from at random to fill the unit count.
		 */
		bool IsAllowedToStartInMultiplayer;

		/*
		**	This is the small icon image that is used to display the object in
		**	the sidebar for construction selection purposes.
		*/
		TStringID<24> CameoFilename;

		// A PCX picture drawn as the sidebar cameo instead of the cameo shape (Ares CameoPCX in the art).
		std::string CameoPCX;

		// The palette name from Palette= in the art, without its theater suffix and extension. Empty when unset.
		std::string PaletteFile;
		const void * CameoData;

		// The cameo drawn for a trainable type once the local player has spied on the barracks or war factory (AltCameo in the art).
		const void * AltCameoData;

		// The PCX picture drawn in place of the alternate cameo (Ares AltCameoPCX in the art).
		std::string AltCameoPCX;

		// The palette file the cameo and the alternate cameo are drawn with, or empty for CAMEO.PAL (Ares CameoPalette in the art).
		std::string CameoPalette;

		/*
		 * Where this type's cameo sorts among the others of its kind on the sidebar, lowest
		 * first.
		 */
		int CameoSortOrder;

		// CameoPriority (Phobos): in Yuri's Revenge's sidebar order, a greater value goes first, before any other rule.
		int CameoPriority;

		/*
		**	The number of animation frames allotted to rotation is specified here.
		**	For an object that has no rotation, this value will be 1. For normal
		**	vehicles this value will be 32. There are some special case units that
		**	have intermediate rotation frames.
		*/
		int Rotation;

		/*
		**	This is the rotational speed of the object. This value represents the
		**	turret or body rotation speed expresses as 360/256ths rotation steps per
		**	game tick.
		*/
		int ROT;

		// TurretROT (Ares): the turret's own rate of turn; -1 when the type sets none, and the turret then turns at ROT.
		int TurretROT;
		int Turret_ROT(void) const { return(TurretROT < 0 ? ROT : TurretROT); }

		/*
		**	This is the distance along the centerline heading in the direction the body
		**	is facing used to reach the center point of the turret. This distance is
		**	in leptons.
		*/
		LEPTON TurretOffset;

		/*
		**	Points you're awarded for destroying an object of this type, and
		**	points you lose if you lose an object of this type.
		*/
		int Points;

		/*
		**	This is the default explosion to use when this vehicle is destroyed.
		*/
		TypeList<AnimTypeClass const *> Explosion;

		/*
		 * These are the animations spent in place of Explosion while scrap wreckage is
		 * switched on. An empty list leaves Explosion in use.
		 */
		TypeList<AnimTypeClass const *> ScrapExplosion;

		/*
		 * This is the particle system that a building of this type runs continuously --
		 * smokestack exhaust, refinery steam -- anchored at the given offset from its center.
		 */
		ParticleSystemTypeClass const * NaturalParticleSystem;

		/*
		 * This is the particle system a refinery building gives off each time a harvester pays out
		 * at it, once for each of the four offsets that is set. An offset of 0,0,0 is unused.
		 */
		ParticleSystemTypeClass const * RefinerySmokeParticleSystem;
		TPoint3D<int> RefinerySmokeOffset[4];
		TPoint3D<int> NaturalParticleLocation;

		/*
		 * These are the particle systems this object gives off as it takes damage, along with
		 * the offset from its center that they are spawned at. The list is sifted at spawn
		 * time -- a spark behaving system supplies the damage sparks and a smoke behaving one
		 * supplies the damage smoke.
		 */
		TypeList<ParticleSystemTypeClass const *> DamageParticleSystems;
		// DamageSparksParticleSystems (Ares): the spark systems a damaged object picks from; empty for the Spark ones above.
		TypeList<ParticleSystemTypeClass const *> DamageSparksParticleSystems;
		// DamageSmokeParticleSystems (Ares): the smoke systems a damaged object picks from; empty for the Smoke ones above.
		TypeList<ParticleSystemTypeClass const *> DamageSmokeParticleSystems;
		TPoint3D<int> DamageSmokeOffset;

		/*
		 * When this is true, DamageSmokeOffset is measured on the screen rather than in the world:
		 * its X and Y go through the isometric view and its Z lifts the particle up the screen.
		 * Particle_System_Offset applies it. It is false by default.
		 */
		bool DamSmkOffScrnRel;

		/*
		 * These are the smoke systems a structure of this type starts when it is destroyed, and the
		 * offset from its location that the system starts at. A smoke behaving system is picked
		 * from the list at random.
		 */
		TypeList<ParticleSystemTypeClass const *> DestroyParticleSystems;
		TPoint3D<int> DestroySmokeOffset;

		/*
		 * This is the voxel layer that this object's shadow is cast from. A model whose
		 * silhouette is dominated by one part can throw a shadow shaped like that part instead
		 * of like the whole body.
		 */
		int ShadowIndex;

		/*
		**	This is the Tiberium storage capacity of the building. The sum of all
		**	building's storage capacity is used to determine how much Tiberium can
		**	be accumulated.
		*/
		int Capacity;

		/*
		 * If this building's turret voxel was built without its pivot resting on the ground,
		 * then this flag will be true. The barrel is then swung about the negated firing
		 * offset rather than the positive one, which puts the pivot back where the artwork
		 * assumed it would be.
		 */
		bool TurretNotExportedOnGround;

		/*
		**	These are the weapons that this techno object is armed with.
		*/
		WeaponDataStruct Weapons[WEAPON_SLOT_COUNT];
		WeaponDataStruct EliteWeapons[WEAPON_SLOT_COUNT];

		// The passenger seats of an open-topped transport, AlternateFLH0 to AlternateFLH4, and one more for each seat
		// beyond five that Passengers allows (Ares). Weapon index -1 reads seat 1, the first entry, in TechnoClass::Weapon_FLH.
		std::vector<TPoint3D<int>> AlternativeFLH;

		// The <weapon>FLH.Burst<n> mountings (Phobos), at index slot * 2 plus 1 for the elite weapon, each listing a
		// mounting per burst shot. Empty unless the art names one.
		BurstMountings BurstFLH;

		/*
		 * If this object cannot be harmed by another object of its own type and house, then
		 * this flag will be true. It stops a mass of identical units from destroying itself
		 * with its own splash damage.
		 */
		bool IsTypeImmune;

		/*
		 * If damage costs this object ammunition, then this flag will be true. Each hit removes
		 * the share of the full load given by its share of full strength, times the multiplier.
		 */
		bool IsDamageReducesReadiness;

		// If this object sprays each burst around itself instead of firing at its target, then this flag will be true.
		bool IsSprayAttack;
		float ReadinessReductionMultiplier;

		// If an object of this type can show that it is hidden behind a building, then this flag will be true.
		bool IsCanBeHidden;

		/*
		 * If this object sees a disguised object for what it really is when it scans for a
		 * target, then this flag will be true.
		 */
		bool IsDetectDisguise;

		// How far a DetectDisguise=yes structure shows disguised objects to its owner, in cells.
		int DetectDisguiseRange;

		/*
		 * If this object may be ordered into shrouded territory, then this flag will be true.
		 * Otherwise a shrouded destination is refused outright and the cursor shows the order
		 * as illegal.
		 */
		bool IsMoveToShroud;

		/*
		 * If this object earns veterancy from its kills, then this flag will be true. Every
		 * kill it scores is credited to its Crew, which is what promotes it toward veteran
		 * and elite rank.
		 */
		bool IsTrainable;

		// A victim of this type gives its killer no experience, bounty, score, last-attacker mark or kill count.
		bool IsDontScore;

		/*
		 * Marks a naval type. A computer house drops naval structures from its base plan once one
		 * of them fails to place.
		 */
		bool IsNaval;

		// Places a vehicle or aircraft cameo with the aircraft, after the ground vehicles, in the classic sidebar order.
		bool IsConsideredAircraft;

		/*
		 * The countries that may build this type, and those that may not, as Ownable bits. -1
		 * places no limit.
		 */
		int RequiredHouses;
		int ForbiddenHouses;

		// The countries a secret lab may give this type to when it draws its item, in the Ownable layout; -1 places no limit (Ares SecretLab.RequiredHouses, SecretLab.ForbiddenHouses).
		int SecretLabRequiredHouses;
		int SecretLabForbiddenHouses;

		/*
		 * The side whose computer houses put this type in their base plans, or -1 for any side.
		 */
		int AIBasePlanningSide;

		/*
		 * A type that needs stolen technology can be built only once its house has stolen that
		 * side's technology.
		 */
		bool IsRequiresStolenAlliedTech;
		bool IsRequiresStolenSovietTech;
		bool IsRequiresStolenThirdTech;

		/*
		 * If this object throws sparks once it has been hurt, then this flag will be true. The
		 * spark system is picked from the DamageParticleSystems list and appears once the
		 * object drops below the condition yellow health level. Cyborg infantry set it, as in
		 * gamemd (TechnoTypeClass::DamageSparks), and the Ares key DamageSparks sets it for any type.
		 */
		bool IsDamageSparks;

		/*
		 * If this object paints a targeting laser onto whatever it is shooting, then this flag
		 * will be true. The laser is a brief cosmetic flourish and is only drawn for a house
		 * the local player controls.
		 */
		bool IsTargetLaser;

		/*
		 * If the veins can neither hurt nor devour this object, then this flag will be true.
		 * The ABILITY_VEIN_PROOF veteran ability grants the same protection to an object whose
		 * type lacks the flag.
		 */
		bool IsImmuneToVeins;

		/*
		 * Whether an EM pulse leaves this type alone, if set. Unset, a structure or vehicle
		 * follows IsCoreDefender and anything else is not immune. In Ares rules an unset Organic
		 * vehicle or aircraft and a structure with nothing to switch off are immune too.
		 */
		std::optional<bool> IsImmuneToEMP;

		/*
		 * The TiberiumHeal flag. It is loaded and checksummed, but nothing acts on it: gamemd
		 * never reads it, so an object does not mend on tiberium or spill it when destroyed.
		 */
		bool IsTiberiumHeal;

		// Harvester.LongScan (Ares): how far in cells this ore gatherer looks for a new ore field, below 0 for the [General] distance.
		int HarvesterLongScan;
		// Harvester.ShortScan (Ares): how far in cells it looks for more ore close by, below 0 for the [General] distance.
		int HarvesterShortScan;

		// TiberiumProof (Ares, for any type): 1 or 0 when written; -1 leaves infantry hurt by tiberium and other types proof.
		signed char TiberiumProof;
		// TiberiumTransmogrify (Ares): this type's visceroid chance, below 0 for the [General] one.
		int TiberiumTransmogrify;
		// TiberiumRemains (Ares): 1 or 0 when written; -1 for TiberiumHeal when [General] TiberiumHealEnabled=yes, else no.
		signed char TiberiumRemains;

		/*
		 * If this object must come to a halt before it may cloak again, then this flag will be
		 * true. It is what keeps a cloaking unit exposed for as long as it keeps moving.
		 */
		bool IsCloakStop;

		/*
		 * If this vehicle is a train, then this flag will be true. A train is pathed along
		 * track instead of over open ground, refuses to be nudged aside by an ally, and is
		 * excused from the scatter and leave-the-map rules that ordinary vehicles follow.
		 */
		bool IsTrain;

		/*
		 * If this aircraft is a dropship, then this flag will be true. A dropship makes for a
		 * docking bay of its own accord, levels its pitch as it settles onto the ground, and
		 * flies neither the approach nor the takeoff profile that other aircraft use.
		 */
		bool IsDropship;

		/*
		 * If an attack on this object should alert a computer controlled owner to defend its
		 * base, then this flag will be true. It is how the AI comes to the rescue of the
		 * objects it cannot afford to lose.
		 */
		bool IsToProtect;

		/// Unused
		bool IsDisableable;

		/*
		 * If this object can never be produced, then this flag will be true. It keeps special
		 * case and scenario-only objects out of the sidebar without having to give them an
		 * unreachable tech level.
		 */
		bool IsUnbuildable;

		/*
		**	Is this object ownable by all sides in a multiplayer game? There are some
		**	special case objects that need this override ability.
		*/
		bool IsDoubleOwned;

		/*
		**	If this object should be completely and always invisible to the enemy, then
		**	this flag will be true.
		*/
		bool IsInvisible;

		/*
		 * If this object is plotted on the radar even for a house that has never discovered
		 * it, then this flag will be true. Only the IsInvisible flag can keep such an object
		 * off the radar.
		 */
		bool IsRadarVisible;

		/*
		**	If this object can serve as a good leader for a group selected
		**	series of objects, then this flag will be true. Unarmed or
		**	ability challenged units do not make good leaders. This flag is
		**	also used to indicate the primary factory when dealing with
		**	buildings.
		*/
		bool IsLeader;

		/*
		**	Does this object have the ability to detect the presence of a nearby
		**	cloaked object?
		*/
		bool IsScanner;

		/*
		**	If this object is always given its proper name rather than a generic
		**	name, then this flag will be true. Typically, civilians and Dr. Moebius
		**	fall under this category.
		*/
		bool IsNominal;

		/*
		**	Does this object type contain a rotating turret?  Gun emplacements, SAM launchers,
		**	and many vehicles contain a turret. If a turret is present, special rendering and
		**	combat logic must be performed.
		*/
		bool IsTurretEquipped;

		// Read from the rules key HasTurretTooltips; nothing in this engine uses it yet.
		bool IsHasTurretTooltips;

		/*
		 * How one part of a turret recoils when the object fires: the distance it slides back in
		 * leptons, and the frames it spends compressing, holding and recovering. A part with no
		 * travel does not move.
		 */
		struct RecoilControlType {
			RecoilControlType(void) : Travel(2), CompressFrames(1), HoldFrames(1), RecoverFrames(1) {}

			int Travel;
			int CompressFrames;
			int HoldFrames;
			int RecoverFrames;
		};

		/*
		 * If this type's turret recoils when it fires, then this flag will be true. Only then do
		 * its turret body and barrel slide back, by the travel of each part.
		 */
		bool IsTurretRecoil;

		RecoilControlType TurretRecoilControl;
		RecoilControlType BarrelRecoilControl;

		/*
		**	Certain objects can be repaired. For buildings, they repair "in place". For units,
		**	they must travel to a repair center to be repaired. If this flag is true, then
		**	allow the player or computer AI to repair the object.
		*/
		bool IsRepairable;

		/*
		**	Does this object contain a crew?  If it does, then when the object is destroyed, there
		**	is a distinct possibility that infantry will "pop out". Only units with crews can
		**	become "heros".
		*/
		bool IsCrew;

		/*
		**	This tells whether this unit should EVER be remapped when it is displayed
		**	on the tactical map. Normally, the unit is remapped, but for certain civilian
		**	object, remapping is not to be performed, regardless of owner.
		*/
		bool IsRemappable;

		/*
		**	Is the unit capable of cloaking?  Only Stealth Tank can do so now.
		*/
		bool IsCloakable;

		// Cloakable.Allowed (Ares): with no, objects of this type never cloak, by themselves, a Cloak Generator or a crate.
		bool IsCloakAllowed;

		// NoShadow=yes gives a voxel object of this type no ground shadow.
		bool IsNoShadow;

		// DisableVoxelCache=yes and DisableShadowCache=yes (art) draw the body or the shadow of a voxel
		// object of this type afresh every frame instead of from the cached image for its facing.
		bool IsDisableVoxelCache;
		bool IsDisableShadowCache;

		/*
		**	Can this object self heal? Mammoth tanks from C&C had this feature.
		*/
		bool IsSelfHealing;

		/*
		 * A value below zero takes the game-wide self healing setting instead.
		 */
		int SelfHealingStep;
		double SelfHealingRate;
		double SelfHealingCap;

		/*
		 * Ares SelfHealing.Amount and SelfHealing.Max, then the Rookie, Veteran and Elite forms of each,
		 * in that order. A value below zero is unset. A set generic value wins over the rank ones.
		 * SelfHealing.CombatDelay is the number of frames after a damaging hit during which no self healing happens.
		 */
		static constexpr int SELF_HEAL_SLOTS = 4;
		int SelfHealingAmount[SELF_HEAL_SLOTS] = {-1, -1, -1, -1};
		double SelfHealingMax[SELF_HEAL_SLOTS] = {-1, -1, -1, -1};
		int SelfHealingCombatDelay;

		/*
		 * These redirect a healing weapon away from the kind of object its owner would
		 * otherwise mend. OmniHealer overrides Mechanic where both are set, and neither
		 * means anything without a weapon that deals negative damage.
		 */
		bool IsMechanic;
		bool IsOmniHealer;

		/*
		**	If this object explodes violently when destroyed, then this flag will be true.
		**	The type of explosion is based on the warhead type and the damage generated
		**	corresponds to the full strength of the object.
		*/
		bool IsExploding;

		// Explodes.KillPassengers (Phobos): 1 or 0 when set, -1 for the [General] value.
		int ExplodesKillPassengers = -1;

		/*
		 * If this object never chooses targets for itself while a human player owns it, then
		 * this flag will be true. The threat scan gives up immediately, so the object fires
		 * only where it is told to. A computer controlled house targets with it normally.
		 */
		bool IsNoAutoFire;

		/*
		**	Some units are equipped with a rotating radar dish. These units have special
		**	animation processing. The rotating radar dish is similar to a turret, but
		**	always rotates and does not affect combat.
		*/
		bool IsRadarEquipped;

		/*
		**	If this building really only has cosmetic idle animation, then this flag will be
		**	true if this animation should run at a relatively constant rate regardless of game
		**	speed setting.
		*/
		bool IsRegulated;

		/*
		 * If this object is reloaded by hand instead of on a timer, then this flag will be
		 * true. Such an object never starts a reload delay of its own; it refills its
		 * ammunition only by visiting a service building, which is how the mine layer works.
		 */
		bool IsManualReload;

		/// Unused
		bool IsVisibleLoad;

		/*
		 * If this object attracts ion storm lightning, then this flag will be true. A powered
		 * lightning rod is struck far more often than anything else nearby, and being one
		 * overrides the ion immunity its team would otherwise grant it.
		 */
		bool IsLightningRod;

		/*
		 * If this object is a hunter seeker drone, then this flag will be true. A hunter
		 * seeker acquires a target of its own the moment it has none, never lands, and flies
		 * through an ion storm unhindered -- it exists only to reach something and die on it.
		 */
		bool IsHunterSeeker;

		// A Hunter Seeker never picks an object of this type as its target (Ares HunterSeeker.Ignore).
		bool IsHunterSeekerIgnored;

		/*
		**	Can this unit squash infantry?  If it can then if the player selects
		**	an (enemy) infantry unit as the movement target, it will ride over and
		**	squish the infantry unit.
		*/
		bool IsCrusher;

		// A Pushy unit still takes click orders and moves while a DirectRocker link holds it (TechnoTypeClass::LoadFromINI, 0x712170).
		bool IsPushy;

		// An OmniCrusher flattens any non-building object it is not allied with, whatever that object's Crushable flag, unless the object is OmniCrushResistant.
		bool IsOmniCrusher;
		bool IsOmniCrushResistant;

		/*
		 * If this vehicle pitches forward as it rolls over whatever it is crushing, then this
		 * flag will be true. The tilt is purely cosmetic, but it lends a heavy vehicle some
		 * weight as it flattens infantry and sandbag walls.
		 */
		bool IsTiltsWhenCrushes;

		/*
		 * If this object travels below the ground rather than across it, then this flag will
		 * be true. It is derived from the movement zone rather than specified on its own, and
		 * it is what lets the movement code route the object through shroud and through
		 * terrain that no surface object could cross.
		 */
		bool IsSubterranean;

		/*
		**	Should player controlled vehicles automatically try to crush nearby infantry
		**	instead of required the player to manually direct them to crush.
		*/
		bool IsAutoCrush;

		/*
		 * If this vehicle eases up to speed and brakes as it nears its destination, then this
		 * flag will be true. The curves are taken from the AccelerationFactor and
		 * DeaccelerationFactor values, and the braking begins at the SlowdownDistance.
		 * Vehicles without this flag simply travel at their target speed throughout.
		 */
		bool IsAccelerates;

		/*
		 * These are the amounts to bias this object's draw depth by while it is passing the
		 * terrain feature each one names, expressed in depth buffer units. Only the largest
		 * bias that currently applies is used, so that the object sorts behind a bridge
		 * column or in front of a cliff face the way the artwork expects.
		 */
		int ZFudgeCliff;
		int ZFudgeColumn;
		int ZFudgeTunnel;
		int ZFudgeBridge;

		//--------------------------------------------------------------------
		TechnoTypeClass(char const * ininame, SpeedType speed);
		virtual ~TechnoTypeClass() override;

		virtual void Serialize(SaveStreamClass & stream) override;
		virtual void Post_Load(void) override;

		virtual void Compute_CRC(CRCEngine & crc) const override;
		bool Is_Two_Shooter(void) const;
		bool Allows_Country_Mask(int mask) const;
		bool Allows_Secret_Lab_Country_Mask(int mask) const;
		virtual bool Is_Immune_To_EMP(void) const;
		virtual bool Legal_Placement(Cell const & pos, HouseClass * house) const;
		virtual int Raw_Cost(void) const;
		bool Is_Flyer(void) const;	// True for anything that fights from the air: aircraft, jumpjet soldiers and hovering vehicles.
		int Max_Passengers(void) const {return(MaxPassengers);}
		TypeList<AnimTypeClass const *> const & Explosion_Set(void) const;
		virtual int Repair_Cost(void) const;
		virtual int Repair_Step(void) const;
		int Self_Heal_Step(int rank = 0) const;
		double Self_Heal_Rate(void) const;
		double Self_Heal_Cap(int rank = 0) const;
		virtual int Flight_Level(void) const;
		virtual void const * Get_Cameo_Data(void) const override;
		std::string const & Get_Cameo_PCX(void) const;
		// A type that both gathers and takes in ore, such as the Slave Miner, answers harvest orders without Harvester=yes.
		bool Is_Gathering_Refinery(void) const { return(IsResourceGatherer && IsResourceDestination); }
		bool Is_Alt_Cameo_Shown(void) const;
		virtual int Cost_Of(HouseClass * house = NULL) const override;
		int Refund(HouseClass const * house, bool unscaled) const;
		virtual int Time_To_Build(void) const override;
		int Time_To_Build_For(HouseClass const & house) const;
		virtual int Get_Ownable(void) const override;
		virtual int Max_Pips(void) const override;
		bool In_Range(Coord const & coord, AbstractClass * target, WeaponTypeClass * weapon, int bonus = 0, int minimum = 0) const;
		virtual bool Read_INI(CCINIClass const & ini) override;

		WeaponDataStruct const * Get_Weapon(int which) const;
		WeaponDataStruct const * Get_Elite_Weapon(int which) const;
		// The mounting a burst shot fires from, counting shots from 0, or NULL when the art names none for that shot.
		Coord Particle_System_Offset(void) const;
		bool Has_Multiple_Turrets(void) const { return(TurretCount > 0); }
		bool Serves_As(TechnoTypeClass const * type) const;
		bool Leaves_By_Roof(void) const {return(Unit.Service.IsExitByRoof.value_or(IsJumpJet || IsBalloonHover));}
		bool Has_Numbered_Weapons(void) const { return(TurretCount > 0 || Unit.Armament.IsMultiWeapon); }
		bool Fires_Turret_Weapon(void) const;
		bool Picks_Of_Many_Weapons(void) const;
		bool Is_Second_Weapon(int which) const;
		int Armed_Slots(void) const;
		int Selectable_Slots(void) const;

		// A weapon position outside the list is ignored.
		void Map_Turret_Weapon(int turret, int weapon) { if (weapon >= 0 && weapon < WEAPON_SLOT_COUNT) TurretWeapon[weapon] = turret; }

		// NoAmmoWeapon and NoAmmoAmount (Ares): a type with limited ammo fires only this weapon, 0 or 1, once its ammo is at or below the amount. -1 uses the weapons as usual.
		int NoAmmoWeapon;
		int NoAmmoAmount;

		// InitialPayload.Types and InitialPayload.Nums (Ares): the types an object carries when it is created, with how many of each.
		std::vector<std::string> InitialPayloadTypes;
		std::vector<int> InitialPayloadNums;

		// NoManualEnter and NoManualUnload (Ares): no enter cursor over this transport, and no deploy cursor on it.
		bool IsNoManualEnter;
		bool IsNoManualUnload;

		// Passengers.Allowed, Passengers.Disallowed and Passengers.BySize (Ares): the type names a transport takes or refuses, and whether a passenger uses room by its Size.
		std::vector<std::string> PassengersAllowed;
		std::vector<std::string> PassengersDisallowed;
		bool IsPassengersBySize;

		// FallRate.Parachute, FallRate.NoParachute and their Max keys (Ares); INT_MIN leaves the engine default.
		int FallRateParachute;
		int FallRateNoParachute;
		int FallRateParachuteMax;
		int FallRateNoParachuteMax;

		// CivilianEnemy (Ares): an object of this type is a target for passive acquisition even when its owner is a neutral house.
		bool IsCivilianEnemy;

		// OmniCrusher.Aggressive (Ares): an OmniCrusher=yes vehicle drives at its target to flatten it.
		bool IsOmniCrusherAggressive;

		// The Experience.* keys (Ares): who gains from a kill and how much.
		bool IsExperienceFromPassengers;
		bool IsExperiencePromotePassengers;
		double ExperiencePassengerModifier;
		bool IsExperienceFromAirstrike;
		double ExperienceAirstrikeModifier;
		double ExperienceMindControlSelfModifier;
		double ExperienceMindControlVictimModifier;
		double ExperienceSpawnOwnerModifier;
		double ExperienceSpawnModifier;

		// EnemyUIName (Ares): the name label an enemy sees on this object, or empty for the generic enemy text.
		std::string EnemyUIName;
		char const * Enemy_Full_Name(void) const;
	private:
		mutable std::string EnemyUINameText;
	public:

		// FakeOf (Ares): the type whose price stands for this type in the health and veterancy selection commands, so a decoy cannot be told apart by them. Empty for none.
		std::string FakeOf;

		// LowSelectionPriority (Phobos): a drag selection leaves this object out when it also catches one without the flag.
		bool IsLowSelectionPriority;
		// NoManualMove (Phobos): the player cannot order this object to move, nor a structure of this type to undeploy.
		bool IsNoManualMove;

		// The CombatAlert keys (Phobos); each tri-state is 1 or 0 when set and -1 for the [AudioVisual] value. CombatAlertNotBuilding keeps
		// a structure on the alert list, and CombatAlertEVA names the EVA line, EVA_UnitsInCombat when empty.
		// AmphibiousUnload and NoQueueUpToUnload (Phobos): 1 or 0 when set, -1 for the [General] value.
		int AmphibiousUnload;
		int NoQueueUpToUnload;

		// NoQueueUpToEnter, its .BoardDistance and AmphibiousEnter (Phobos): 1 or 0 (a distance in leptons) when set, -1 for the [General] value.
		int NoQueueUpToEnter;
		int NoQueueUpToEnterBoardDistance;
		int AmphibiousEnter;

		int CombatAlert;
		int CombatAlertNotBuilding;
		int CombatAlertUseFeedbackVoice;
		int CombatAlertUseAttackVoice;
		int CombatAlertUseEVA;
		std::string CombatAlertEVA;
		// ShieldType (Phobos): the number of the shield type an object of this type starts with, or -1 for none.
		int ShieldType;

		// The art Palette: a palette file (without extension) the object is drawn with in place of its house colour scheme palette; empty for none.
		std::string PaletteName;

		/*
		**	This is a pointer to the wake shape (as needed by the gunboat).
		*/
		static void const * WakeShapes;

		static TechnoTypeClass * From_Name(char const * name);

	private:
		void Read_General_INI(CCINIClass const & ini);
		void Read_Movement_INI(CCINIClass const & ini);
		void Read_Abilities_INI(CCINIClass const & ini);
		void Read_Targeting_INI(CCINIClass const & ini);
		void Read_Bounty_INI(CCINIClass const & ini);
		void Read_Insignia_INI(CCINIClass const & ini);
		void Read_Insignia_States_INI(CCINIClass const & ini);
		void Read_Attach_Effect_INI(CCINIClass const & ini);
		void Read_AutoDeath_INI(CCINIClass const & ini);
		void Read_Interceptor_INI(CCINIClass const & ini);
		void Read_Force_Weapon_INI(CCINIClass const & ini);
		void Read_Passenger_Deletion_INI(CCINIClass const & ini);
		void Read_Attack_Move_INI(CCINIClass const & ini);
		void Read_Drain_Display_INI(CCINIClass const & ini);
		void Read_Effect_Attach_INI(CCINIClass const & ini);
		void Read_Spawns_INI(CCINIClass const & ini);
		void Read_Jumpjet_INI(CCINIClass const & ini);
		void Read_Airstrike_INI(CCINIClass const & ini);
		void Read_Destruction_INI(CCINIClass const & ini);
		void Read_Weapons_INI(CCINIClass const & ini);
		void Read_Transport_INI(CCINIClass const & ini);
		void Read_Gattling_INI(CCINIClass const & ini);
		void Read_Deploy_INI(CCINIClass const & ini);
		void Read_Turret_INI(CCINIClass const & ini);
		void Read_Effects_INI(CCINIClass const & ini);
		void Read_Ammo_INI(CCINIClass const & ini);
		void Read_Production_INI(CCINIClass const & ini);
		void Read_AI_INI(CCINIClass const & ini);
		void Read_Sounds_INI(CCINIClass const & ini);
		void Read_Art_INI(void);
		void Read_Weapon_FLH_INI(void);
		void Read_Weapon_Voices_INI(CCINIClass const & ini);
		void Read_Burst_FLH_INI(BurstMountings & mountings, char const * stance);
		void Read_Burst_FLH_Slot_INI(BurstMountings & mountings, int slot, char const * key);
};
