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

/* $Header: /CounterStrike/WEAPON.H 1     3/03/97 10:26a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : WEAPON.H                                                     *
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

#include <string>
#include <vector>

#include "abstype.h"
#include "effecttype.h"
#include "radtype.h"
#include "rgb.h"
#include "typelist.h"
#include "weaponkeys.h"

#include "armor.hh"
#include "mph.hh"
#include "threat.hh"
#include "wave.hh"
#include "weapon.hh"

class ParticleSystemTypeClass;
class AnimTypeClass;
class WarheadTypeClass;
class BulletTypeClass;
class ShapeSet;
class HouseClass;
class AbstractClass;
class TechnoClass;


/**********************************************************************
**	This is the constant data associated with a weapon. Some objects
**	can have multiple weapons and this class is used to isolate and
**	specify this data in a convenient and selfcontained way.
*/
class WeaponTypeClass : public AbstractTypeClass
{
		typedef AbstractTypeClass BASECLASS;

	public:
		WeaponTypeClass(char const * ininame = NULL);
		~WeaponTypeClass(void);

		virtual ClassID Class_ID(void) const override;

		static WeaponType From_Name(char const * name);

		virtual void Serialize(SaveStreamClass & stream) override;

		virtual RTTIType Fetch_RTTI(void) const override {return(RTTI_WEAPONTYPE);}

		virtual void Compute_CRC(CRCEngine &) const override;

		static WeaponTypeClass *Find_Or_Make(const char * name);
		// Unlike Find_Or_Make, returns NULL for a name no rules file declared, and never creates a weapon.
		static WeaponTypeClass *Find_Declared(const char * name);

		char const * Name(void) const {return(IniName);}
		bool Read_INI(CCINIClass const & ini);
		void Ensure_Defaults(void);
		ThreatType Allowed_Threats(void) const;
		bool Is_Wall_Destroyer(void) const;
		bool Anim_Picks_By_Facing(void) const;
		bool Applies_Damage(void) const {return(ApplyDamage < 0 ? !IsSonic && !UseFireParticles : ApplyDamage != 0);}

		void Init_Max_Speed(void);

		/*
		 * This is the damage inflicted upon everything the weapon's beam or wave passes
		 * over, as opposed to the Attack damage its projectile delivers at the target
		 * itself. Only the sonic and railgun weapons wash their path this way.
		 */
		int AmbientDamage;

		/*
		**	This is the number of shots this weapon first (in rapid succession).
		**	The normal value is 1, but for the case of two shooter weapons such as
		**	the double barreled gun turrets of the Mammoth tank, this value will be
		**	set to 2.
		*/
		int Burst;

		// Strafing.Shots (Phobos): shots an aircraft fires in one strafing run with this weapon, at least 1.
		int StrafingShots;
		// Burst.Delays (Phobos): frames after each burst shot, the last value repeating for later shots. Empty, or a
		// negative value, keeps the stock delay for that shot.
		TypeList<int> BurstDelays;
		// CanTarget and CanTargetHouses (Phobos): the targets and target houses the weapon may fire at, as PhobosRules
		// AffectedTarget and AffectedHouse flags. Both default to all.
		unsigned CanTarget;
		unsigned CanTargetHouses;
		// IsSingleColor (Phobos): a laser drawn as a house colored one, in LaserInnerColor.
		bool IsSingleColor;
		// AreaFire.Target (Phobos): where an AreaFire weapon strikes, as a PhobosRules::AreaFireTarget.
		unsigned AreaFireTarget;
		// ExtraWarheads (Phobos): warheads that go off after the main one where the projectile bursts, each with its
		// damage, chance and kind of detonation; with RollChances, each roll that succeeds picks one of them by
		// RandomWeights<n> instead.
		TypeList<WarheadTypeClass const *> ExtraWarheads;
		std::vector<int> ExtraWarheadsDamageOverrides;
		std::vector<double> ExtraWarheadsDetonationChances;
		std::vector<int> ExtraWarheadsFullDetonation;
		std::vector<double> ExtraWarheadsRollChances;
		std::vector<std::vector<int>> ExtraWarheadsRandomWeights;
		// The AttachEffect.* keys (Phobos): the effects a shot attaches to and removes from the object it is fired at.
		EffectAttachRules EffectAttach;
		EffectRequirementRules EffectRequire;
		// The rounds of its firer's ammunition one shot uses (Ares Ammo=). With 0 a shot uses none and does not restart the reload timer.
		int AmmoUse;

		/*
		**	This is the unit class of the projectile fired. A subset of the unit types
		**	represent projectiles. It is one of these classes that is specified here.
		**	If this object does not fire anything, then this value will be BULLET_NONE.
		*/
		BulletTypeClass const * Bullet;

		/*
		**	This is the damage (explosive load) to be assigned to the projectile that
		**	this object fires. For the rare healing weapon, this value is negative.
		*/
		int Attack;

		/*
		**	Speed of the projectile launched.
		*/
		MPHType MaxSpeed;

		/*
		**	Warhead to attach to the projectile.
		*/
		WarheadTypeClass const * WarheadPtr;

		/*
		**	Objects that fire (which can be buildings as well) will fire at a
		**	frequency controlled by this value. This value serves as a count
		**	down timer between shots. The smaller the value, the faster the
		**	rate of fire.
		*/
		int ROF;

		/*
		**	When this object fires, the range at which it's projectiles travel is
		**	controlled by this value. The value represents the number of cells the
		**	projectile will travel. Objects outside of this range will not be fired
		**	upon (in normal circumstances).
		*/
		LEPTON Range;

		/*
		 * This is the distance the projectile is fueled for, expressed in leptons. A fueled
		 * projectile burns this down as it flies and detonates when it runs out, so that a
		 * missile cannot chase an evading target forever.
		 */
		LEPTON ProjectileRange;

		/*
		 * This is the closest a target may be before this weapon refuses to fire upon it,
		 * expressed in leptons. If zero, then the weapon has no minimum range.
		 */
		LEPTON MinimumRange;

		/*
		**	This is the typical sound generated when firing.
		*/
		TypeList<int> Sound;

		/*
		**	This is the animation to display at the firing coordinate.
		*/
		TypeList<AnimTypeClass const *> Anim;

		/*
		 * When set, a list of 16, 32 or 64 Anim entries also picks its entry by the direction of the
		 * shot, as an eight-entry list does. Yuri's Revenge picks by direction only for eight entries.
		 */
		bool IsExtendedAnimFacings;

		/*
		 * This points to the particle system type this weapon spawns when it fires. The
		 * flame, spark and railgun weapons carry their effect -- and their damage -- in that
		 * system rather than in a projectile.
		 */
		ParticleSystemTypeClass *AttachedParticleSystem;

		/*
		 * This is the color of the bright core of the laser beam this weapon draws.
		 */
		RGBClass LaserInnerColor;

		/*
		 * This is the color of the glow drawn around that core. If it is black, then no
		 * outer glow is drawn at all.
		 */
		RGBClass LaserOuterColor;

		/*
		 * This is how far each color channel of the outer glow may wander from
		 * LaserOuterColor. A fresh offset is picked every frame, so the glow shimmers
		 * instead of sitting at one flat color.
		 */
		RGBClass LaserOuterSpread;

		/*
		 * If this weapon attacks with a stream of fire particles rather than a projectile,
		 * then this flag will be true. The firer must stand still to use it, and cannot fire
		 * again until the particle system it spawned has burned itself out.
		 */
		bool UseFireParticles;

		/*
		 * If this weapon attacks with a spray of sparks rather than a projectile, then this
		 * flag will be true. Like the fire weapon, it can only be used standing still and
		 * only once the previous spray has finished.
		 */
		bool UseSparkParticles;

		/*
		 * If this weapon fires a railgun beam, then this flag will be true. The beam damages
		 * everything standing along its line at the instant it is fired, and is drawn as a
		 * particle system that must expire before the weapon can be fired again.
		 */
		bool IsRailgun;

		// IsDetachedRailgun (Ares): the weapon draws the railgun beam but may fire again before the beam has faded.
		bool IsDetachedRailgun;

		// Bolt.Color1 to Bolt.Color3 (Ares): the colours of the three strands of an electric bolt. Bit n of the mask is set when
		// Bolt.Color(n+1) is written; a strand without one keeps the palette colour.
		int BoltColorMask;
		RGBClass BoltColor[3];

		// Bolt.ParticleSystem (Ares): the sparks an electric bolt starts at its target end, used when HasBoltParticleSystem is
		// set; NULL there means none. Otherwise the bolt uses [CombatDamage] DefaultSparkSystem.
		bool HasBoltParticleSystem;
		ParticleSystemTypeClass * BoltParticleSystem;

		// Beam.Color (Ares): the colour of the radiation beam, in place of the chrono or radiation colour.
		bool HasBeamColor;
		RGBClass BeamColor;

		// Beam.IsHouseColor (Ares): the radiation beam takes the firer's house laser colour, in place of any other.
		bool IsBeamHouseColor;

		// Beam.Duration and Beam.Amplitude (Ares): how long a radiation beam shows and how far it arches; -1 keeps the stock values.
		int BeamDuration;
		double BeamAmplitude;

		// LaserThickness (Ares): the width in pixels of this weapon's laser; 1 is the stock line.
		int LaserThickness;

		// Wave.Color and Wave.Intensity (Ares): what a sonic, magnetron or laser wave of this weapon adds to each colour channel,
		// as a constant and in proportion to the pixel it covers, in 256ths. Both are unset until the weapon names one.
		bool HasWaveColor;
		int WaveColor[3];
		bool HasWaveIntensity;
		int WaveIntensity[3];

		// Wave.IsHouseColor (Ares): the wave adds the firer's house laser colour in place of Wave.Color.
		bool IsWaveHouseColor;

		// Wave.IsLaser and Wave.IsBigLaser (Ares): the weapon draws a laser wave from the muzzle to the target. The stock
		// IsBigLaser key does not set IsWaveBigLaser.
		bool IsWaveLaser;
		bool IsWaveBigLaser;
		// The laser wave a shot draws, or WAVE_NONE: Wave.IsLaser draws the wider band and wins when both keys are set.
		WaveType Laser_Wave(void) const;

		// Wave.ReverseAgainstVehicles, Buildings, Infantry, Aircraft and Others (Ares): the wave is drawn from the target back to the firer. -1 follows IsMagBeam, which reverses a wave at a vehicle.
		int WaveReverseVehicles;
		int WaveReverseBuildings;
		int WaveReverseInfantry;
		int WaveReverseAircraft;
		int WaveReverseOthers;
		bool Wave_Is_Reversed_Against(int rtti) const;
		// The Burst.Delays frames after the given number of burst shots, or -1 for the stock delay.
		int Burst_Delay(int shots_fired) const;
		// Whether CanTarget or CanTargetHouses leaves out anything.
		bool Has_Target_Filter(void) const;
		void Read_Extra_Warheads_INI(CCINIClass const & ini);
		void Read_Effect_Attach_INI(CCINIClass const & ini);
		void Read_Effect_Requirement_INI(CCINIClass const & ini);
		// Whether CanTarget, CanTargetHouses and the AttachEffect.Required* and Disallowed* keys let the firer shoot at the target.
		bool Allows_Target(TechnoClass const * firer, AbstractClass const * target) const;

		// Cursor.Attack and Cursor.AttackOutOfRange (Ares): the mouse cursor names for a target in range and out of range.
		std::string CursorAttack;
		std::string CursorAttackOutOfRange;

		/*
		 * If this weapon always lobs its shot in a high arc, then this flag will be true.
		 * Other weapons resort to an arc only when the target sits high enough overhead that
		 * a flat shot would bury itself in the ground between.
		 */
		bool IsLobber;

		/*
		 * If the explosion of this weapon's projectile should light up the terrain around
		 * it, then this flag will be true.
		 */
		bool IsBright;

		/*
		 * This is the number of game frames that the laser beam remains drawn for. The beam
		 * fades toward the end of that time rather than simply vanishing.
		 */
		char LaserDuration;

		/*
		 * If the glow that accompanies the laser beam should be the wider of the two sizes,
		 * then this flag will be true.
		 */
		bool IsBigLaser;

		/*
		 * If this weapon attacks with a sonic wave rather than a projectile, then this flag
		 * will be true. The wave rolls out to the target damaging everything it crosses, and
		 * the firer cannot fire again until it has arrived.
		 */
		bool IsSonic;

		// ApplyDamage (Ares): 1 or 0 as the weapon says, or -1 for yes unless the weapon is IsSonic or UseFireParticles.
		signed char ApplyDamage;

		// The weapon draws a magnetron beam to its target.
		bool IsMagBeam;

		// A DecloakToFire=no weapon fires while its owner stays cloaked.
		bool IsDecloakToFire;

		// An AreaFire weapon always strikes the firer's own cell.
		bool IsAreaFire;

		// A NeverUse second weapon is never chosen; the object always fires its first.
		bool IsNeverUse;

		// Is this weapon's range measured from the center of the firer's cell rather than from the firer itself?
		bool IsCellRangefinding;

		// Can a vehicle fire this weapon without first turning its body or turret to the target?
		bool IsOmniFire;

		// DistributedWeaponFire: read and saved as Yuri's Revenge does, but nothing in the game acts on it.
		bool IsDistributedFire;

		// With RevealOnFire=no, firing this weapon does not reveal the firer to the target's owner.
		bool IsRevealOnFire;

		// With TerrainFire=yes, the attack cursor shows over terrain objects and IsARock cells that this weapon would fire at.
		bool IsTerrainFire;

		// How many frames a DisguiseWhenStill vehicle stays open to computer targeting after it fires this weapon.
		int DisguiseFakeBlinkTime;

		// Is this weapon's laser drawn in its firer's house color rather than its own laser colors?
		bool IsHouseColor;

		/*
		**	Increase the weapon speed if the target is flying.
		*/
		bool IsTurboBoosted;

		/*
		**	If potential targets of this weapon should be scanned for
		**	nearby friendly structures and if found, firing upon the target
		**	would be discouraged, then this flag will be true.
		*/
		bool IsSupressed;

		/*
		**	If this weapon is equipped with a camera that reveals the
		**	area around the firer, then this flag will be true.
		*/
		bool IsCamera;

		// A mind control weapon with InfiniteMindControl keeps taking units over past its Damage, at a cost to its firer.
		bool IsInfiniteMindControl;

		// Can a passenger fire this weapon from inside an open-topped transport, and with which firing animation?
		bool IsFireInTransport;

		// FireWhileMoving=no keeps a unit with a destination from firing this weapon; BalloonHover units are exempt.
		bool IsFireWhileMoving;

		// Does this weapon draw a wavy beam from its muzzle to its target as it fires?
		bool IsRadBeam;

		// With IsRadEruption=yes, each shot also throws an arching radiation beam to each cell around the firer.
		bool IsRadEruption;

		// The radiation this weapon leaves where it goes off, reaching its warhead's CellSpread.
		int RadLevel;
		// RadType (Phobos): the kind of radiation, a number of Rule->RadiationKinds.
		int RadType = RadiationTypes::GENERAL;

		// Does firing take the firer off the map, to ride its projectile?
		bool IsLimboLaunch;

		// Does the firer drop its target after one shot?
		bool IsFireOnce;

		// Abductor (Ares): a hit pulls an eligible target into the firer's passenger hold instead of damaging it.
		bool IsAbductor;

		// Abductor.AbductBelowPercent (Ares): the largest share of its maximum strength a target may have left to be abducted.
		double AbductBelowPercent;

		// Abductor.Anim (Ares): played where the target was taken from.
		AnimTypeClass const * AbductAnim;

		// Abductor.ChangeOwner (Ares): does the target change to the firer's house?
		bool IsAbductChangeOwner;

		// Abductor.MaxHealth (Ares): the most strength a target may have to be abducted. 0 sets no limit.
		int AbductMaxHealth;

		// Abductor.Temporal (Ares): does a temporal warhead of this weapon abduct its target when the warp finishes, rather
		// than the hit abducting it?
		bool IsAbductTemporal;

		// IvanBomb.* (Ares): what a bomb this weapon plants does, in place of the [CombatDamage] and [AudioVisual] settings. A
		// setting the weapon does not write is -1 (IVAN_SOUND_UNSET for a sound, NULL or empty for the rest, and a flag for a number) and leaves that
		// setting in charge.
		bool HasIvanDelay;
		int IvanDelay;
		WarheadTypeClass const * IvanWarhead;
		bool HasIvanDamage;
		int IvanDamage;
		int IvanAttachSound;
		int IvanTickingSound;
		static int const IVAN_SOUND_UNSET = -2;
		std::string IvanImage;
		int IvanDetachable;
		int IvanDetonateOnSell;
		int IvanDestroysBridges;
		int IvanCanDetonateTimeBomb;

		// IvanBomb.DeathBomb (Ares): a bomb this weapon plants on an enemy goes off only when its carrier dies or it is set off by hand.
		bool IsIvanDeathBomb;

		// IvanBomb.DeathBombOnAllies (Ares): the same for a bomb planted on the planter's own or an allied object.
		bool IsIvanDeathBombOnAllies;

		// IvanBomb.CanDetonateDeathBomb (Ares): 1 or 0 when written, -1 for [CombatDamage] CanDetonateDeathBomb.
		int IvanCanDetonateDeathBomb;

		// The frames each flicker image of the bomb icon shows, or below 0 for [CombatDamage] IvanIconFlickerRate (Ares IvanBomb.FlickerRate).
		int IvanFlickerRate;

		// The icon file IvanBomb.Image names, found the first time a bomb of this weapon is drawn. Not saved.
		mutable ShapeSet const * IvanImageData;
		mutable bool IvanImageLooked;
		AnimTypeClass const * OpenToppedAnim;

		// The keys Phobos adds.
		WeaponKeys Keys;

		// Played at the muzzle of a garrisoned structure each time an occupant fires this weapon.
		AnimTypeClass const * OccupantAnim;

		// Played on each occupant killed by an Assaulter soldier that fires this weapon as its primary.
		AnimTypeClass const * AssaultAnim;

		/*
		**	If this weapon requires charging before it can fire, then this
		**	flag is true. In actuality, this only applies to the Tesla coil
		**	which has specific charging animation. The normal rate of fire
		**	value suffices for all other cases.
		*/
		bool IsElectric;

		/*
		 * If this weapon zaps its target with a laser beam, then this flag will be true. The
		 * colors and lifetime of that beam are given by the Laser fields above.
		 */
		bool IsLaser;

		// With MigAttackCursor=yes, an infantryman shows the airstrike cursor over a structure that allows C4.
		bool IsMigAttackCursor;

		// With SabotageCursor=yes, an infantryman shows the demolition cursor over anything this weapon would attack.
		bool IsSabotageCursor;

		// An electric bolt is drawn from the muzzle to the target, in the alternate color when set.
		bool IsElectricBolt;

		// Mask strength of the laser beam or electric bolt this weapon draws, from 0 (none) to 255. Not saved.
		unsigned char EmissiveStrength;

		// Firing hands the target to the firer's spawned aircraft or missiles instead of launching a projectile.
		bool IsSpawner;

		// Firing destroys the firer instead of launching a projectile; its death weapon does the damage.
		bool IsSuicide;

		// Firing draws a ring of lasers around the firer that ends in a beam at the target, which does the damage.
		bool IsDiskLaser;

		// Firing over a Drainable structure drains its power, or its owner's money for a refinery, until the firer leaves.
		bool IsDrainWeapon;
		bool IsAlternateColor;

		/*
		 * If this weapon cannot be fired during an ion storm, then this flag will be true.
		 */
		bool IsIonSensitive;
};

ArmorType Armor_From_Name(char const * name);
