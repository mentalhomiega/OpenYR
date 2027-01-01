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

/* $Header: /CounterStrike/WARHEAD.H 1     3/03/97 10:26a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : WARHEAD.H                                                    *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : 05/17/96                                                     *
 *                                                                                             *
 *                  Last Update : May 17, 1996 [JLB]                                           *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

#include "abstype.h"
#include "attacheffect.h"
#include "crit.h"
#include "effecttype.h"
#include "warheadkeys.h"
#include "flyingtext.h"
#include "shieldtype.h"
#include "typelist.h"

#include "armor.hh"
#include "voc.hh"

#include <optional>
#include <vector>

class AnimTypeClass;
class TechnoTypeClass;
class ParticleSystemTypeClass;
class VoxelAnimTypeClass;
class WeaponTypeClass;

// The house a vehicle goes to when a KillDriver warhead takes its driver.
enum KillDriverOwnerType {
	KILLDRIVER_OWNER_SPECIAL,
	KILLDRIVER_OWNER_CIVILIAN,
	KILLDRIVER_OWNER_NEUTRAL
};

/**********************************************************************
**	Each of the warhead types has specific characteristics. This structure
**	holds these characteristics.
*/
class WarheadTypeClass : public AbstractTypeClass
{
		typedef AbstractTypeClass BASECLASS;

	public:
		WarheadTypeClass(char const * ininame = NULL);
		virtual ~WarheadTypeClass(void) override;

		virtual ClassID Class_ID(void) const override;

		virtual void Serialize(SaveStreamClass & stream) override;

		virtual void Detach(AbstractClass const * target, bool all = true) override;

		virtual RTTIType Fetch_RTTI(void) const override;

		virtual void Compute_CRC(CRCEngine &) const override;

		bool Read_INI(CCINIClass const & ini);

		// The damage multiplier against an armor type; 1 for a type this warhead has not read.
		double Versus(ArmorType armor) const;
		bool Is_Mind_Control_Removal_Silent(bool permanent) const;
		bool Is_Decloaking_Damaged_Targets(void) const;
		void Read_Shield_INI(CCINIClass const & ini);
		void Read_Crit_INI(CCINIClass const & ini);
		void Read_Launch_SW_INI(CCINIClass const & ini);

		// Fires the LaunchSW weapons for the house at the cell the warhead burst in.
		void Launch_Super_Weapons(Coord const & coord, HouseClass * house) const;

		// Pays the house the TransactMoney credits and shows them where the warhead burst, or over the firer.
		void Transact_Money(Coord const & coord, HouseClass * house, TechnoClass const * firer) const;
		void Read_Money_INI(CCINIClass const & ini);
		void Read_Effect_Attach_INI(CCINIClass const & ini);

		// Whether this warhead's weapons may fire at an object of the armor type at all, as when ordered to.
		bool Can_Force_Fire(ArmorType armor) const;

		// Whether this warhead's weapons may fire back at an attacker of the armor type.
		bool Can_Retaliate(ArmorType armor) const;

		// Whether this warhead's weapons may pick an object of the armor type as a target on their own.
		bool Can_Passive_Acquire(ArmorType armor) const;
		bool Is_Bridge_Absolute_Destroyer(void) const;

	private:
		void Size_Armor_Tables(void);

	public:

		static WarheadTypeClass *Find_Or_Make(const char *name);
		static WarheadTypeClass *From_Name(char const * name);

		/*
		 * This is the chance, per point of damage inflicted, that the blast will crater the
		 * ground beneath it. The damage must first exceed the DeformThreshhold before the
		 * roll is made at all.
		 */
		double Deform;

		/*
		**	The warhead damage is reduced depending on the the type of armor the
		**	defender has. This table is what gives weapons their "character".
		**	It has an entry for every armor type, declared ones included.
		*/
		std::vector<double> Modifier;

		// Whether Versus.<armor> set the entry, so a declared armor's default no longer applies.
		std::vector<bool> IsModifierSet;

		/*
		 * The targeting switches per armor type: -1 follows the multiplier, 0 forbids and 1
		 * allows, from Versus.<armor>.ForceFire, .Retaliate and .PassiveAcquire.
		 */
		std::vector<signed char> ForceFire;
		std::vector<signed char> Retaliate;
		std::vector<signed char> PassiveAcquire;

		/*
		 * This is the fraction of the damage that reaches an infantryman who is lying prone,
		 * where one means full damage. A prone infantryman still always takes at least one
		 * point of damage, however small the fraction.
		 */
		double ProneDamage;

		// The share of the damage a deployed infantryman takes, who is never prone (Ares Damage.Deployed).
		double DeployedDamage;

		/*
		 * Damage at or below this amount will never crater the ground, however lucky the
		 * Deform roll would have been.
		 */
		int DeformThreshhold;

		/*
		**	Which explosion set to use for warhead impact.
		*/
		TypeList<AnimTypeClass const *> ExplosionSet;

		/*
		**	This specifies the infantry death animation to use if the infantry dies as
		**	a result of a warhead of this type.
		*/
		int InfantryDeath;

		/*
		**	This value control how damage from this warhead type will reduce
		**	over distance. The larger the number, the less the damage is reduced
		**	the further the distance from the source of the damage.
		*/
		int SpreadFactor;

		/*
		 * This is how long, expressed in game frames, an infantryman caught by a "webby"
		 * warhead stays paralyzed and struggling.
		 */
		int WebDuration;

		/*
		 * The web duration is randomly adjusted by up to this many frames in either
		 * direction, so that a group of webbed infantry does not break free all at once.
		 */
		int WebDurationVariation;

		/*
		 * This is the radius, expressed in cells, of the area that a "webby" warhead covers
		 * with web when it detonates.
		 */
		int WebRadius;

		/*
		 * This is the percentage of its speed that a limpet drone robs from the object it
		 * attaches to (0 - 100), slowing its body and turret rotation by the same amount.
		 * A value of zero means this warhead carries no limpet at all.
		 */
		unsigned int LimpetFactor;

		/*
		 * Pointer to the particle system this warhead releases where it detonates. A "webby"
		 * warhead spawns one in every cell it webs. If NULL, then no particles are released.
		 */
		ParticleSystemTypeClass *Particle;

		/*
		**	If this warhead type can destroy walls, then this flag will be true.
		*/
		bool IsWallDestroyer;

		/*
		 * If this warhead entangles infantry in a web rather than damaging them, then this
		 * flag will be true. Everything caught within the WebRadius is paralyzed and left
		 * struggling for the duration, and takes no damage at all.
		 */
		bool IsWebby;

		/*
		 * The blast reaches CellSpread cells from where the warhead goes off. Damage falls off
		 * in a straight line from the full amount at the point of impact to PercentAtMax of it
		 * at that distance.
		 */
		float CellSpread;
		float PercentAtMax;

		// A WallAbsoluteDestroyer warhead knocks down any wall in its blast outright.
		bool IsWallAbsoluteDestroyer;

		// BridgeAbsoluteDestroyer (Ares): 1 or 0 when written, -1 to leave it to whether this is the IonCannonWarhead.
		int BridgeAbsoluteDestroyer;

		/*
		 * A NukeMaker warhead does no damage where it goes off. Instead it drops the
		 * NukePayload weapon's projectile onto its target from high above.
		 */
		bool IsNukeMaker;

		// A MindControl warhead takes its target over for the firer instead of damaging it.
		bool IsMindControl;

		// A temporal warhead erases its target over time instead of damaging it.
		bool IsTemporal;

		// A radiation warhead does no damage to an ImmuneToRadiation type.
		bool IsRadiation;

		// A parasite warhead puts its firer inside the target instead of hurting it.
		bool IsParasite;

		// A Culling warhead of a giant squid's grapple kills a victim already in poor health instead of damaging it.
		bool IsCulling;

		// The Culling.*BelowHealth thresholds and Culling.*Chance odds in percent for a rookie, veteran and elite
		// firer (Ares). The defaults give the stock squid: red victims, or yellow ones too for an elite firer.
		int CullingBelowHealth[3];
		int CullingChance[3];

		// An Ivan bomb warhead fixes a time bomb to its target instead of hurting it.
		bool IsIvanBomb;

		// With AffectsAllies=no, the warhead does nothing to objects of its firer's allies.
		bool IsAffectsAllies;

		// With AffectsEnemies=no, the warhead does nothing to objects of a house that is not an ally of its firer's (Ares).
		bool IsAffectsEnemies;

		// A Psychedelic warhead drives what it hits berzerk for as many frames as the damage it would have done.
		bool IsPsychedelic;

		// A PsychicDamage warhead spares ImmuneToPsionicWeapons types; a Poison warhead spares ImmuneToPoison types.
		bool IsPsychicDamage;

		// Bullets= is read and kept; nothing in the game tests it.
		bool IsBullets;

		// An ElectricAssault warhead charges an allied Overpowerable structure instead of hurting it.
		bool IsElectricAssault;

		// ElectricAssaultLevel (Phobos): how much one soldier with this warhead counts as it charges a structure.
		int ElectricAssaultLevel = 1;

		// The other keys Phobos adds to warheads.
		WarheadKeys Keys;
		WarheadEffectKeys Effects;
		WarheadKillKeys Kills;
		WarheadHoldKeys Hold;
		WarheadShotKeys Shot;
		WarheadBlastKeys Blast;
		DebrisKeys Debris;

		// The bursts without animations left of AnimList.CreationInterval, for bursts that no object fired.
		mutable int BlastAnimWait = 0;

		// The weapon calls its firer's airstrike planes onto the target instead of hitting it.
		bool IsAirstrike;

		// The warhead lifts the vehicle it hits with the Locomotor it names, and its firer holds it there.
		bool IsLocomotor;

		// A PenetratesBunker warhead reaches the vehicle inside a bunker and leaves the bunker unharmed.
		bool IsPenetratesBunker;
		ClassID Locomotor;
		bool IsPoison;

		// The range, in pixels, of the sideways and vertical screen shake the warhead's detonation starts.
		int ShakeXlo;
		int ShakeXhi;
		int ShakeYlo;
		int ShakeYhi;

		// A BombDisarm warhead removes the Ivan bomb from its target instead of hurting it.
		bool IsBombDisarm;

		// A parasite whose weapon has a Paralyzes warhead holds its victim still for this many frames after each bite.
		int Paralyzes;

		// A CausesDelayKill warhead leaves an EligibleForDelayKill structure at 1 strength and destroys it
		// DelayKillFrames later at the blast's center, up to DelayKillAtMax times that at the CellSpread edge.
		bool IsCausesDelayKill;
		int DelayKillFrames;
		float DelayKillAtMax;

		// Above zero, the light flash of a Bright blast takes this share of the largest flash, whatever the damage.
		float CombatLightSize;

		// Malicious=no (Ares) keeps a hit on an ore miner from raising the miner-under-attack alert.
		bool IsMalicious;

		// NukeFlash.Duration (Ares): frames the map-wide flash fades in, -1 until set; see Nuke_Flash_Duration.
		int NukeFlashDuration;
		int Nuke_Flash_Duration(void) const;

		// Frames of the ion cannon's shockwave that a detonation shows, 0 for none (Ares IonCannon.Ripple, once Ripple.Radius).
		int IonRipple;

		// Whether IonCannon.Ripple or Ripple.Radius is written; an IonCannon warhead's shockwave otherwise runs its whole length.
		bool HasIonRipple;

		// IonCannon (Ares): where the warhead goes off it also sets off an ion cannon blast, with its animations, damage and shockwave.
		bool IsIonCannon;

		// IonCannon.Damage (Ares): the damage of this warhead's ion blast, used when HasIonCannonDamage is set; otherwise IonCannonDamage.
		bool HasIonCannonDamage;
		int IonCannonDamage;

		// IonCannon.Warhead (Ares): the warhead of this warhead's ion blast, used when HasIonCannonWarhead is set, NULL for no
		// damage; otherwise IonCannonWarhead.
		bool HasIonCannonWarhead;
		WarheadTypeClass const * IonCannonWarhead;

		// IonCannon.Blast (Ares): the animation of this warhead's ion blast on land, used when HasIonCannonBlast is set, NULL for
		// none; otherwise IonBlast.
		bool HasIonCannonBlast;
		AnimTypeClass const * IonCannonBlast;

		// IonCannon.Beam (Ares): the second animation of this warhead's ion blast, used when HasIonCannonBeam is set, NULL for
		// none; otherwise IonBeam.
		bool HasIonCannonBeam;
		AnimTypeClass const * IonCannonBeam;

		// IonCannon.Rock (Ares): whether this warhead's ion blast rocks the voxel units its shockwave reaches.
		bool IsIonCannonRock;

		// A disguise warhead makes its firer look like the soldier it hits.
		bool IsMakesDisguise;

		/*
		**	If this warhead can destroy wooden walls, then this flag will be true.
		*/
		bool IsWoodDestroyer;

		/*
		**	Does this warhead damage tiberium?
		*/
		bool IsTiberiumDestroyer;

		/*
		**	Only effective against infantry?
		*/
		bool IsOrganic;

		/*
		 * If this warhead sets what it hits alight, then this flag will be true. A terrain
		 * object struck by it catches fire, and a building shows pieces of flame as it
		 * drops through a damage level.
		 */
		bool IsSparky;

		/*
		 * If this warhead is a sonic one, then this flag will be true. A foot that it damages
		 * throws off any parasite eating it, and a weapon carrying it takes the attack cursor over
		 * an allied foot that has a parasite inside.
		 */
		bool IsSonic;

		/*
		 * If this warhead burns rather than blasts, then this flag will be true. Fire melts
		 * the ice it lands on, but it cannot bring down a destroyable cliff, so the attack
		 * cursor will not offer one as a target.
		 */
		bool IsFire;

		/*
		 * If this warhead throws up a splash when it strikes water, then this flag will be
		 * true. Such a blast picks its animation from the splash list in the rules rather
		 * than from its own explosion set.
		 */
		bool IsConventional;

		/*
		 * If this warhead rocks the vehicles caught in the blast, then this flag will be
		 * true. Everything within three cells is tipped by the explosion, with the force
		 * scaled by the damage -- a weak enough blast rocks nothing at all.
		 */
		bool IsRocker;

		/*
		 * If this warhead rocks a unit it strikes instead of blasting it, then this flag will be
		 * true. Against a unit the blast deals no damage and throws no shrapnel; the rocking
		 * force is the damage scaled by [AudioVisual] DirectRockingCoefficient. Any other target
		 * takes the warhead's normal effect.
		 */
		bool IsDirectRocker;

		/*
		 * If this warhead lights up the terrain around the blast, then this flag will be
		 * true. The explosion drops a spotlight whose size grows with the damage.
		 */
		bool IsBright;

		// The color channels the flash of this warhead's bright shots leaves out, which tints the light.
		bool IsCLDisableRed;
		bool IsCLDisableGreen;
		bool IsCLDisableBlue;

		/*
		 * If this warhead detonates as an electromagnetic pulse rather than as a blast, then
		 * this flag will be true. Its impact animation is also picked at random rather than
		 * chosen according to the strength of the damage.
		 */
		bool IsEMEffect;

		/*
		 * If this warhead is what the veins and the veinhole monster attack with, then this
		 * flag will be true. Such damage arrives with no source object, so a unit hurt by it
		 * retaliates against the veinhole that owns the veins it is standing in.
		 */
		bool IsVeinhole;

		/*
		 * The debris a shot from this warhead throws where it detonates, when MaxDebris is above zero.
		 * The piece count is drawn from MinDebris up to one less than MaxDebris.
		 */
		int MaxDebris;
		int MinDebris;

		// The voxel pieces thrown in list order, each type up to its DebrisMaximums figure.
		TypeList<VoxelAnimTypeClass const *> DebrisTypes;
		TypeList<int> DebrisMaximums;

		// The effect this warhead attaches to the objects it hits (Ares AttachEffect).
		AttachEffectTypeClass AttachEffect;

		// A KillDriver warhead takes the driver of a vehicle it hits instead of damaging it (Ares). The vehicle goes to
		// the KillDriver.Owner house, and loses its rank with KillDriver.RemoveVeterancy. KillDriver.KillBelowPercent
		// limits the effect to vehicles at or below that share of their health, and KillDriver.Chance is the chance per hit.
		bool IsKillDriver;
		KillDriverOwnerType KillDriverOwner;
		double KillDriverBelowPercent;
		double KillDriverChance;
		bool IsKillDriverRemoveVeterancy;

		// How many leptons above the ground a blast must be to damage objects in the air; -1 damages them for a blast on the ground too (Ares DamageAirThreshold).
		int DamageAirThreshold;

		// A PreventScatter warhead does not make the units it hits scatter, whatever their type or abilities allow (Ares).
		signed char PreventScatter;		// Below 0 where the warhead does not say: Warhead.PreventScatter of Phobos decides.
		bool Is_Scatter_Prevented(void) const;

		// EffectsRequireDamage (Ares): the KillDriver and AttachEffect effects of this warhead apply only to an object the hit
		// damages by at least one point.
		bool IsEffectsRequireDamage;

		// EffectsRequireVerses (Ares): those effects apply only to an object whose armor has a nonzero Verses. With no, they
		// also apply at 0%.
		bool IsEffectsRequireVerses;

		// EMP.Duration and EMP.Cap (Ares): a warhead with a nonzero EMP.Duration changes the EMP counter of each object its blast
		// damages, instead of creating a pulse. A positive duration disables the object and a negative one reactivates it;
		// the cap decides how repeated hits combine.
		int EMPDuration;
		int EMPCap;

		// Sonar.Duration (Ares): the frames an object the warhead hits is kept from cloaking, as a sonar pulse does. 0 does nothing.
		int SonarDuration;

		// EMP.Sparkles (Ares): the animation an object this warhead stuns shows while it is stunned, in place of the one its type
		// or [General] EMPulseSparkles names. NULL leaves it to them.
		AnimTypeClass const * EMPSparkles;

		// IronCurtain.Duration and IronCurtain.Cap (Ares): a warhead with a nonzero IronCurtain.Duration puts each object it hits
		// under the Iron Curtain for that many frames, or shortens the curtain it is under if the duration is negative. The cap
		// decides how repeated hits combine.
		int IronCurtainDuration;
		int IronCurtainCap;

		// IronCurtain.Flash (Ares): 1 or 0 when the warhead sets whether its hits on Iron Curtained objects flash, -1 for [AudioVisual] IronCurtainFlash.
		int IronCurtainFlash;

		// DisableWeapons.Duration (Ares): the frames an object this warhead hits cannot fire.
		int DisableWeaponsDuration;

		// CellSpread.MaxAffect (Ares): the most hits one object takes from one blast of this warhead, the nearest ones; -1 for no limit.
		int CellSpreadMaxAffect;

		// Temporal.HealthFactor (Ares), 0 to 1: how far a warped object's lost health shortens the warp that is left.
		double TemporalHealthFactor;

		// Flash.Duration (Ares): the frames an object this warhead hits flashes, when the warhead's effects reach it.
		int FlashDuration;

		// AllowZeroDamage (Ares): a blast of this warhead with no damage still reaches the objects in its spread.
		bool IsAllowZeroDamage;

		// RelativeDamage and its per-kind percentages (Ares), each from -100 to 100: a hit takes that share of the victim's full
		// strength, or of its current health when negative, in place of the damage the shot carries.
		bool IsRelativeDamage;
		int RelativeDamageBuildings;
		int RelativeDamageAircraft;
		int RelativeDamageInfantry;
		int RelativeDamageVehicles;
		int RelativeDamageTerrain;

		// UnitLost.Suppress (Ares): a unit this warhead kills does not make EVA announce a lost unit.
		bool IsUnitLostSuppress;

		// RemoveDisguise and RemoveMindControl (Phobos): a hit strips a disguise or ends conventional mind control.
		// RemoveMindControl.Silent and DecloakDamagedTargets are 1 or 0 when set, -1 for the rules value.
		bool IsRemoveDisguise;

		// CombatAlert.Suppress (Phobos): 1 or 0 when set. Unset, a hit from a warhead with Malicious=no raises no combat alert.
		int CombatAlertSuppress;
		bool IsRemoveMindControl;
		int RemoveMindControlSilent;
		int DecloakDamagedTargets;

		// LaunchSW and its switches (Phobos): the super weapons, by type number, that go off at the blast point. RealLaunch (the
		// default) needs each one charged in the firing house; IgnoreInhibitors and IgnoreDesignators skip the weapon's
		// inhibitor and designator lists, and designators are skipped by default.
		std::vector<int> LaunchSW;
		bool IsLaunchSWRealLaunch;
		bool IsLaunchSWIgnoreInhibitors;
		bool IsLaunchSWIgnoreDesignators;

		// LaunchSW.DisplayMoney, .Houses and .Offset (Phobos): the launched weapon's Money.Amount shows as floating text over the blast.
		FlyingMoneyKeys LaunchSWDisplayMoney;

		// TransactMoney (Phobos): credits the firing house gains (negative: loses) where the warhead bursts. TransactMoney.Display,
		// .Houses and .Offset show them as floating text, over the firer instead of the blast with TransactMoney.Display.AtFirer.
		int TransactMoney;
		FlyingMoneyKeys TransactMoneyDisplay;
		bool IsTransactMoneyDisplayAtFirer;

		// The Shield.* keys (Phobos): how the warhead treats a Phobos shield. An unset override keeps the shield type's
		// value; the Types lists hold shield type numbers, and an empty one leaves Shield.AffectTypes to decide.
		bool IsShieldPenetrate;
		bool IsShieldBreak;
		TypeList<AnimTypeClass const *> ShieldBreakAnim;
		TypeList<AnimTypeClass const *> ShieldHitAnim;
		bool IsShieldSkipHitAnim;
		bool IsShieldHitFlash;
		WeaponTypeClass * ShieldBreakWeapon;
		std::optional<double> ShieldAbsorbPercent;
		std::optional<double> ShieldPassPercent;
		std::optional<int> ShieldReceivedDamageMinimum;
		std::optional<int> ShieldReceivedDamageMaximum;
		double ShieldReceivedDamageMinMultiplier;
		double ShieldReceivedDamageMaxMultiplier;
		std::vector<int> ShieldAffectTypes;
		std::vector<int> ShieldPenetrateTypes;
		std::vector<int> ShieldBreakTypes;
		// The Shield.Respawn.*, Shield.SelfHealing.* and Shield.AttachTypes keys: what the warhead changes about the
		// shields of the objects it hits.
		ShieldModifierRules ShieldRespawn;
		ShieldModifierRules ShieldSelfHealing;
		ShieldAttachRules ShieldAttach;
		// Whether the warhead attaches, removes or retimes the shield of an object it hits.
		bool Has_Shield_Modifiers(void) const {return(ShieldRespawn.Is_Set() || ShieldSelfHealing.Is_Set() || ShieldAttach.Is_Set());}

		// The Crit.* keys (Phobos): chance-based extra damage on the objects the warhead hits.
		CritRules Crit;

		// The AttachEffect.* keys (Phobos): the effects the warhead attaches to and removes from the objects it hits.
		EffectAttachRules EffectAttach;
		EffectSuppressRules EffectSuppress;

		// DieSound.Override and VoiceDie.Override (Ares): the sound and voice an object this warhead kills plays instead of its
		// own; VOC_NONE when set is silence.
		bool IsDieSoundOverridden;
		VocType DieSoundOverride;
		bool IsVoiceDieOverridden;
		VocType VoiceDieOverride;

		// AffectsOwner (Ares): whether the warhead affects objects of the house that fired it. Without the key it follows AffectsAllies.
		bool IsAffectsOwner;
		bool IsAffectsOwnerSet;

		// DeathWeapon.Suppress, .SuppressVehicles and .SuppressInfantry (Ares): an object this warhead kills sets off no death
		// weapon when its type is listed, or when it is a vehicle or infantry and the matching switch is on.
		TypeList<TechnoTypeClass *> DeathWeaponSuppress;
		bool IsDeathWeaponSuppressVehicles;
		bool IsDeathWeaponSuppressInfantry;

		// MindControl.Permanent (Ares): a MindControl=yes warhead takes its target for good, as the psychic dominator does.
		bool IsMindControlPermanent;
		bool Is_Death_Weapon_Suppressed(TechnoTypeClass const * type) const;

		// Does this warhead make a pulse at the blast point, as EMEffect=yes does without EMP.Duration under stock rules?
		bool Is_EM_Pulse(void) const;

		// Does a blast of this warhead reach the objects in its spread when the shot carries no damage? Webby, AllowZeroDamage,
		// an attached effect and an EMP.Duration are effects that need no damage, as Mental Omega's zero damage hacking weapons use.
		bool Reaches_At_Zero_Damage(void) const;

		// The animation an infantryman not marked NotHuman=yes dies with when this warhead kills him, in place of InfDeath (Ares
		// InfDeathAnim). An animation with MakeInfantry mutates him into that infantry type for the killer's house.
		AnimTypeClass const * InfDeathAnim;

		// PreImpactAnim (Ares): played where a projectile with this warhead hits. The blast and its damage follow when it ends. The
		// NUKE warhead plays NUKEBALL when this is not set.
		AnimTypeClass const * PreImpactAnim;

		// PreImpactAnim.Moves (Ares): the projectile follows its PreImpactAnim and goes off where that animation ends, on its cell.
		bool IsPreImpactAnimMoves;

};
