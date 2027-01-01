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

/* $Header: /CounterStrike/RULES.H 1     3/03/97 10:25a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : RULES.H                                                      *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : 05/12/96                                                     *
 *                                                                                             *
 *                  Last Update : May 12, 1996 [JLB]                                           *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

#include "advancedai/attackplan.h"
#include "boxed.h"
#include "ccini.h"
#include "animkeys.h"
#include "computerai.h"
#include "face.h"
#include "flyingtext.h"
#include "mission.hh"
#include "objectdisplay.h"
#include "phobosdraw.h"
#include "phobosgeneral.h"
#include "phobosglobals.h"
#include "interfacekeys.h"
#include "terrainkeys.h"
#include "projectilekeys.h"
#include "weaponkeys.h"
#include "radtype.h"
#include "unitkeys.h"
#include "warheadkeys.h"
#include "tunnelnet.h"

#include "diff.hh"

#include <climits>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

class AircraftTypeClass;
class AnimTypeClass;
class BuildingTypeClass;
class BulletTypeClass;
class InfantryTypeClass;
class OverlayTypeClass;
class ParticleSystemTypeClass;
class SaveStreamClass;
class SmudgeTypeClass;
class UnitTypeClass;
class VoxelAnimTypeClass;
class WarheadTypeClass;
class TerrainTypeClass;
class WeaponTypeClass;
struct PhobosTechnoGlobals;

class DifficultyClass
{
	public:
		double FirepowerBias;
		double GroundspeedBias;
		double AirspeedBias;
		double ArmorBias;
		double ROFBias;
		double CostBias;
		double BuildSpeedBias;

		double RepairDelay;
		double BuildDelay;

		bool IsBuildSlowdown;
		bool IsWallDestroyer;
		bool IsContentScan;

		// Carries one difficulty level's settings to or from a save game.
		template<typename S>
		void Serialize(S & stream)
		{
			stream.Serialize(FirepowerBias);
			stream.Serialize(GroundspeedBias);
			stream.Serialize(AirspeedBias);
			stream.Serialize(ArmorBias);
			stream.Serialize(ROFBias);
			stream.Serialize(CostBias);
			stream.Serialize(BuildSpeedBias);
			stream.Serialize(RepairDelay);
			stream.Serialize(BuildDelay);
			stream.Serialize(IsBuildSlowdown);
			stream.Serialize(IsWallDestroyer);
			stream.Serialize(IsContentScan);
		}
};

class TechnoTypeClass;

// A prerequisite group that [GenericPrerequisites] adds beyond the stock ones (Ares).
struct GenericPrerequisiteClass
{
	std::string Name;
	TypeList<int> Buildings;

	// [General] Prerequisite<Name>Alternate: objects that satisfy the group when no member building is owned.
	TypeList<TechnoTypeClass const *> Alternates;

	void Serialize(SaveStreamClass & stream);
};

class RulesClass
{
	public:
		RulesClass(void);
		~RulesClass(void);

		void Initialize(CCINIClass const & ini);

		// Puts every value back to what it is when the program starts. The object types are left alone.
		void Reset(void);

		void Read_Left_Out_Of_Saves(void);

		bool Addition(CCINIClass const & ini);

		// The prerequisite entry a group name stands for: a STRUCT_G_ code, or nothing when no group has the name.
		std::optional<int> Prerequisite_Group(char const * name) const;
		// The buildings that satisfy a group code; NULL for a code that names no group.
		TypeList<int> const * Prerequisite_Group_Buildings(int group) const;
		// The [GenericPrerequisites] group of a code below the stock ones; NULL for a stock or unknown code.
		GenericPrerequisiteClass const * Custom_Prerequisite_Group(int group) const;
		bool Generic_Prerequisites(CCINIClass const & ini);
		void Team_Script_Lists(CCINIClass const & ini);

		bool Special_Weapons(CCINIClass const & ini);
		bool Audio_Visual_Rules(CCINIClass const & ini);
		bool Crate_Rules(CCINIClass const & ini);
		bool Combat_Damage(CCINIClass const & ini);
		bool Radiation(CCINIClass const & ini);
		bool Elevation_Model(CCINIClass const & ini);
		bool Color_Schemes(CCINIClass const & ini);

		bool General(CCINIClass const & ini);
		bool MPlayer(CCINIClass const & ini);
		bool Heap_Maximums(CCINIClass const & ini);

		/// These are prefixed with Do to seperate them from the globals they iterate.
		bool Do_InfantryTypes(CCINIClass const & ini);
		bool Do_HouseTypes(CCINIClass const & ini);
		bool Do_VehicleTypes(CCINIClass const & ini);
		bool Do_AircraftTypes(CCINIClass const & ini);
		bool Do_Sides(CCINIClass const & ini);
		bool Do_Theaters(CCINIClass const & ini);
		bool Do_SuperWeaponTypes(CCINIClass const & ini);
		bool Do_BuildingTypes(CCINIClass const & ini);
		bool Do_TerrainTypes(CCINIClass const & ini);
		bool Do_TeamTypes(CCINIClass const & ini);
		bool Do_SmudgeTypes(CCINIClass const & ini);
		bool Do_OverlayTypes(CCINIClass const & ini);
		bool Do_AnimTypes(CCINIClass const & ini);
		bool Do_VoxelAnimTypes(CCINIClass const & ini);
		bool Do_WeaponTypes(CCINIClass const & ini);
		bool Do_WarheadTypes(CCINIClass const & ini);
		bool Do_ParticleTypes(CCINIClass const & ini);
		bool Do_ParticleSystemTypes(CCINIClass const & ini);
		bool Do_Tiberiums(CCINIClass const & ini);

		bool AI(CCINIClass const & ini);
		bool Global_Controls(CCINIClass const & ini);
		bool Powerups(CCINIClass const & ini);
		bool Land_Types(CCINIClass const & ini);
		bool IQ(CCINIClass const & ini);
		bool Jumpjet_Controls(CCINIClass const & ini);
		bool Difficulty(CCINIClass const & ini);
		bool Do_Movies(CCINIClass const & ini);
		bool Objects(CCINIClass const & ini);

		void Save(SaveStreamClass & stream);
		void Load(SaveStreamClass & stream);

		void Serialize(SaveStreamClass & stream);

		// A checksum of the values in force, for comparing the machines of a match. The sounds are left out of it.
		std::uint32_t Match_Checksum(void);

		void Detach(AbstractClass const * target, bool all = true);

		static int Get_Rule_Unique_ID(void);
		static int Get_Art_Unique_ID(void);
		static int Get_AI_Unique_ID(void);

		static void Load_Art_INI(void);

	public:
		/*
		 * This is the damage dealt by the explosion when an ammunition barrel is set off.
		 */
		int AmmoCrateDamage;

		// OverlayExplodeThreshold (Ares): an Explodes=yes overlay goes off only from a blast stronger than this; 0 keeps the stock
		// rule that any blast sets it off.
		int OverlayExplodeThreshold;

		// A garrisoned structure multiplies its occupants' damage by OccupyDamageMultiplier,
		// divides their reload time by OccupyROFMultiplier and searches OccupyWeaponRange cells.
		double OccupyDamageMultiplier;
		double OccupyROFMultiplier;
		int OccupyWeaponRange;

		// A passenger firing from inside an open-topped transport multiplies its damage by this.
		double OpenToppedDamageMultiplier;

		// BerserkROFMultiplier (Ares): a berserk object's reload time is multiplied by this.
		double BerserkROFMultiplier;

		// CrushSpeed: the fraction of its full speed that a vehicle with Accelerates=yes is held to while it crushes sandbags. The default, 1.0, holds it to
		// nothing: real Yuri's Revenge and Mental Omega runs show no such cap (the 0.2 of the drive code, 0x4B0F20, can be set by a mod).
		double CrushSpeed;

		// A passenger firing from inside an open-topped transport reaches this many cells farther.
		int OpenToppedRangeBonus;

		// What a passenger itself adds when firing out of any open-topped transport, on top of the
		// transport's own values, unless its type sets OpenTransport.RangeBonus or
		// OpenTransport.DamageMultiplier (Phobos).
		int OpenTransportRangeBonus;
		double OpenTransportDamageMultiplier;

		// The [CombatDamage] AutoDeath.AllowLimboed, AutoDeath.TechnosDontExist.AllowLimboed and
		// AutoDeath.TechnosExist.AllowLimboed values for types that do not set their own (Phobos).
		bool IsAutoDeathAllowLimboed;
		bool IsAutoDeathTechnosDontExistAllowLimboed;
		bool IsAutoDeathTechnosExistAllowLimboed;

		// The [CombatDamage] Shrapnel.AffectsGround and Shrapnel.AffectsBuildings values for projectiles that do not set
		// their own (Phobos).
		bool IsShrapnelAffectsGround;
		bool IsShrapnelAffectsBuildings;

		// A vehicle in a bunker multiplies its damage and rate of fire by these and reaches this many cells farther.
		double BunkerDamageMultiplier;
		double BunkerROFMultiplier;
		int BunkerWeaponRangeBonus;

		// Played as a bunker takes a vehicle in and lets it out.
		VocType BunkerWallsUpSound;
		VocType BunkerWallsDownSound;

		// Played as an InfantryAbsorb or UnitAbsorb structure takes an object in and lets it out.
		VocType EnterBioReactorSound;
		VocType LeaveBioReactorSound;

		// A temporal weapon fired from an open-topped transport lets go beyond this many cells.
		int OpenToppedWarpDistance;

		// The mission a computer player's vehicle or soldier takes when its EMP wears off (Ares EMPAIRecoverMission).
		// MISSION_NONE, the default here, keeps the mission it had, as stock Yuri's Revenge does.
		MissionType EMPAIRecoverMission;

		/*
		 * Ivan bombs go off IvanTimedDelay frames after they are planted, doing IvanDamage through
		 * IvanWarhead; their icon flickers every IvanIconFlickerRate frames.
		 */
		WarheadTypeClass const * IvanWarhead;
		int IvanDamage;
		int IvanTimedDelay;

		// Can the player set off an Ivan bomb early by clicking the object carrying it?
		bool IsCanDetonateTimeBomb;

		// The same for a death bomb, which only Ares IvanBomb.DeathBomb weapons plant.
		bool IsCanDetonateDeathBomb;

		// AutoRepel (Ares): a computer house's objects pick a civilian attacking one of its allies' objects as a target.
		bool IsAutoRepel;

		// PlayerAutoRepel (Ares): the same for a human player's objects.
		bool IsPlayerAutoRepel;

		// Whether chronoshifted infantry destroys a vehicle it lands on; when not, the infantry dies (Ares ChronoInfantryCrush).
		bool IsChronoInfantryCrush;

		// Whether a CloningFacility=yes structure that also has Factory set copies nothing, as the Ares manual says
		// (ours: [General] CloningFacilityIgnoresFactories).
		bool IsCloningFacilityIgnoresFactories;

		// The weapon an exploding object without a weapon of its own sets off as it dies.
		WeaponTypeClass * DeathWeapon;
		int IvanIconFlickerRate;
		VocType BombTickingSound;
		VocType BombAttachSound;

		// How many frames the Iron Curtain protects what it covers, and the animation played where it lands.
		int IronCurtainDuration;
		AnimTypeClass const * IronCurtainInvokeAnim;

		// The animation a missile silo plays where its nuclear missile takes off.
		AnimTypeClass const * NukeTakeOff;

		/*
		 * The chronosphere: the marker over the chosen units, the blasts at both ends of the
		 * warp, the animation at each warped unit's old and new position, and the default
		 * sounds played there.
		 */
		AnimTypeClass const * ChronoPlacement;
		AnimTypeClass const * ChronoBlast;
		AnimTypeClass const * ChronoBlastDest;
		AnimTypeClass const * WarpIn;
		AnimTypeClass const * WarpOut;

		// Played where a temporal weapon erases its target, and every 24 frames over an object being warped.
		AnimTypeClass const * WarpAway;
		AnimTypeClass const * ChronoSparkle1;

		VocType ChronoInSound;
		VocType ChronoOutSound;

		// The looping sounds of the chronoshift screen effect: the first swirl, then the second.
		VocType LetsDoTheTimeWarpOutAgain;
		VocType LetsDoTheTimeWarpInAgain;

		/*
		 * The frames the computer waits, by its difficulty (Easy, Normal, Hard), before it digs in a
		 * Deployer soldier that is on guard (InfantryClass::Do_Guard_Deploy, 0x521320).
		 */
		TypeList<int> AIAutoDeployFrameDelay;

		/*
		 * The paradrop superweapons: the infantry types each side's planes carry and how many
		 * of each, how close to the target a plane starts dropping, and the spy plane's camera
		 * sound and how many frames apart it photographs.
		 */
		TypeList<InfantryTypeClass const *> AllyParaDropInf;
		TypeList<int> AllyParaDropNum;
		TypeList<InfantryTypeClass const *> SovParaDropInf;
		TypeList<int> SovParaDropNum;
		TypeList<InfantryTypeClass const *> YuriParaDropInf;
		TypeList<int> YuriParaDropNum;
		TypeList<InfantryTypeClass const *> AmerParaDropInf;
		TypeList<int> AmerParaDropNum;
		int ParadropRadius;

		/*
		 * Whether a paratrooper lands only on a cell inside the usable map area. When this is
		 * true, a drop onto a cell outside that area stays aboard, as one onto a cell the
		 * paratrooper cannot enter does, and the plane tries again at its next drop. When it
		 * is false, a paratrooper lands on any cell it can enter.
		 */
		bool ParadropInUsableArea;
		VocType SpyPlaneCamera;
		int SpyPlaneCameraFrames;

		/*
		 * The lightning storm: how long it rages after a warning delay, how often a cloud
		 * gathers over its center and around it, how far around and how far apart, and
		 * what each bolt does.
		 */
		int LightningStormDuration;
		int LightningStormDeferment;
		int LightningStormDamage;
		WarheadTypeClass const * LightningWarhead;
		int LightningHitDelay;
		int LightningScatterDelay;
		int LightningCellSpread;

		// How many cells away from a randomly placed storm cloud a structure with LightningRod=yes still draws it in.
		int LightningRodRange;
		int LightningSeparation;
		bool LightningPrintText;
		TypeList<AnimTypeClass const *> WeatherConClouds;
		TypeList<AnimTypeClass const *> WeatherConBolts;

		// The fires that burn on a badly damaged structure (RulesClass::DamageFireTypes).
		TypeList<AnimTypeClass const *> DamageFireTypes;
		AnimTypeClass const * WeatherConBoltExplosion;
		TypeList<int> LightningSounds;
		VocType StormSound;

		// The psychic reveal's radius in cells, and the sounds of the Yuri superweapons.
		int PsychicRevealRadius;
		VocType PsychicRevealActivateSound;
		VocType GeneticMutatorActivateSound;
		VocType PsychicDominatorActivateSound;

		/*
		 * The genetic mutator either explodes through MutateExplosionWarhead or turns the
		 * infantry around its target into brutes through MutateWarhead. A mutated infantryman
		 * leaves an animation whose MakeInfantry entry picks the AnimToInfantry type it becomes.
		 */
		bool MutateExplosion;

		/*
		 * Whether the genetic mutator mutates infantry of the firing house and its allies as well
		 * as enemies. Yuri's Revenge mutates every infantryman it reaches, so this defaults to yes.
		 */
		bool MutateFriendly;
		WarheadTypeClass const * MutateWarhead;
		WarheadTypeClass const * MutateExplosionWarhead;
		TypeList<InfantryTypeClass const *> AnimToInfantry;

		// The force shield: its radius in cells, how long it lasts, and the power outage it costs.
		int ForceShieldRadius;
		int ForceShieldDuration;
		int ForceShieldBlackoutDuration;
		int ForceShieldPlayFadeSoundTime;
		AnimTypeClass const * ForceShieldInvokeAnim;

		/*
		 * The psychic dominator: its two animations, how far through the first it fires, the
		 * damage it deals, how many cells out it takes units over, and the animation over each.
		 */
		AnimTypeClass const * DominatorFirstAnim;
		AnimTypeClass const * DominatorSecondAnim;
		int DominatorFireAtPercentage;
		int DominatorDamage;
		WarheadTypeClass const * DominatorWarhead;
		int DominatorCaptureRange;
		AnimTypeClass const * PermaControlledAnimationType;

		// Mind control: the ring over a controlled unit, and the sound of a capture.
		AnimTypeClass const * ControlledAnimationType;
		VocType YuriMindControlSound;

		// Played where a new vehicle, infantryman or aircraft is when it is built, unless its type sets CreateSound.
		VocType CreateUnitSound;
		VocType CreateInfantrySound;
		VocType CreateAircraftSound;

		// Played where a destroyed aircraft hits the ground or the water, unless its type sets its own.
		VocType ImpactLandSound;
		VocType ImpactWaterSound;

		// Played at a structure that a hit takes below half strength or into the red, unless its type sets a DamageSound.
		VocType BuildingDamageSound;

		// Played as a DiskLaser weapon starts drawing its ring.
		VocType DiskLaserChargeUp;

		// Played when an airstrike is called in.
		VocType AirstrikeAttackVoice;

		// Played to the player when the designator of an airstrike under way is lost and the planes turn home.
		VocType AirstrikeAbortSound;

		// Played when a destroyed slave miner's slaves are freed.
		VocType SlavesFreeSound;

		// How far a slave looks for ore, how close ore must be for a deployed miner to stay, how far
		// a mobile miner looks for a place to deploy, how much farther new ore must be before a
		// deployed miner moves, and the frames before a player's idle miner goes looking itself.
		LEPTON SlaveMinerSlaveScan;
		LEPTON SlaveMinerShortScan;
		LEPTON SlaveMinerLongScan;
		LEPTON SlaveMinerScanCorrection;
		int SlaveMinerKickFrameDelay;

		// Played at a crate the player collects, by the crate's result.
		VocType CrateMoneySound;
		VocType CrateRevealSound;
		VocType CrateFireSound;
		VocType CrateArmourSound;
		VocType CrateSpeedSound;
		VocType CrateUnitSound;
		VocType CratePromoteSound;

		// The colors of the beam an IsRadBeam weapon draws: RadColor normally, ChronoBeamColor for a temporal warhead.
		RGBClass RadColor;
		RGBClass ChronoBeamColor;

		// When it is not 0,0,0, every line trail is drawn in this color instead of its type's LineTrailColor.
		RGBClass LineTrailColorOverride;

		// The [ColorAdd] table, numbered from 0 in listed order: each entry is a red, green and blue amount added to a tint.
		// Red and blue are 5-bit values and green is 6-bit, as in RGB565. LaserTargetColor picks the entry that tints a structure an airstrike designator marks; 0 leaves it untinted.
		std::vector<RGBClass> ColorAdd;
		int LaserTargetColor;

		// IronCurtainColor picks the ColorAdd entry that tints a vehicle under the Iron Curtain. 0 is the empty entry.
		int IronCurtainColor;

		// The ColorAdd entry that tints a structure, and its animations, while a Force Shield holds it.
		int ForceShieldColor;

		// BerserkColor picks the ColorAdd entry that tints a berserk unit. 0 is the empty entry.
		int BerserkColor;

		/*
		 * Radiation: a site lasts RadDurationMultiple frames per point of level, loses a step every
		 * RadLevelDelay frames and dims its light every RadLightDelay frames. Every
		 * RadApplicationDelay frames an object on a radiated cell takes the cell's level, capped at
		 * RadLevelMax, times RadLevelFactor as damage through RadSiteWarhead.
		 */
		int RadDurationMultiple;
		int RadApplicationDelay;
		int RadLevelMax;

		/*
		 * Elevation model: a firer whose projectile is SubjectToElevation gains ElevationIncrementBonus
		 * cells of range for every ElevationIncrement levels it stands above its target, up to
		 * ElevationBonusCap cells.
		 */
		int ElevationIncrement;
		double ElevationIncrementBonus;
		double ElevationBonusCap;
		// Radiation settings that follow the elevation model; the Radiation note above describes the first ones.
		int RadLevelDelay;
		int RadLightDelay;
		double RadLevelFactor;
		double RadLightFactor;
		double RadTintFactor;
		WarheadTypeClass const * RadSiteWarhead;
		// Mind control: the sounds of a release and of an overloaded controller's death.
		VocType MindClearedSound;
		// RemoveMindControl.Silent and MindControl.Permanent.ReplaceSilent (Phobos): a warhead that ends mind control, or
		// a permanent capture that replaces it, skips the release sound.
		bool IsRemoveMindControlSilent;
		bool IsMindControlPermanentReplaceSilent;
		// RadialIndicatorVisibility (Phobos): the houses, as seen from a structure's owner, that see its radial indicator
		// besides the owner. Read only when set, which also shows the indicator to observers.
		bool IsRadialIndicatorVisibilitySet;
		unsigned RadialIndicatorVisibility;
		VocType MasterMindOverloadDeathSound;
		// Mind control: how long the link line shows after a capture.
		int MindControlAttackLineFrames;
		// Mind control overload: past each OverloadCount, an InfiniteMindControl firer takes OverloadDamage every OverloadFrames frames.
		TypeList<int> OverloadCount;
		TypeList<int> OverloadDamage;
		TypeList<int> OverloadFrames;

		// A computer team waiting on a minor super weapon gives up unless it is at least this far charged.
		double AIMinorSuperReadyPercent;

		// How a computer house defends against a super weapon aimed near its base: the chance in percent, by difficulty slot, that it raises its force shield, how many frames the shield stays wanted, and how close to the base a strike must land.
		TypeList<int> AISuperDefenseProbability;
		int AISuperDefenseFrames;
		LEPTON AISuperDefenseDistance;

		// The weights a computer house rolls against to decide what a unit it takes over does, by its situation.
		TypeList<int> AICaptureNormal;
		TypeList<int> AICaptureWounded;
		TypeList<int> AICaptureLowPower;
		TypeList<int> AICaptureLowMoney;
		int AICaptureLowMoneyMark;
		double AICaptureWoundedMark;

		/*
		 * These are the two visceroid types. A small visceroid is spawned where infantry
		 * dies in tiberium, and when two of them meet one is promoted to the large type
		 * while the other is destroyed.
		 */
		UnitTypeClass const * LargeVisceroid;
		UnitTypeClass const * SmallVisceroid;

		/*
		 * This is the vehicle type whose artwork a harvester is drawn with while it is
		 * dumping its load, so the unloading frames need not live in the harvester's art.
		 */
		UnitTypeClass const * UnloadingHarvester;

		/*
		 * This is how far, expressed in cells, an aircraft reveals the shroud around
		 * itself when it opens fire into ground it cannot see.
		 */
		int AttackingAircraftSightRange;

		/*
		 * This scales the travel speed of a subterranean unit while it is underground,
		 * and divides the time it spends nosing down into the ground.
		 */
		double TunnelSpeed;

		/*
		 * The TiberiumHeal interval, expressed in minutes, between Ares tiberium heal steps
		 * (TiberiumHealEnabled); gamemd never reads it.
		 */
		double TiberiumHeal;

		/*
		 * These are the buildings a hunter-seeker drone launches from. The super weapon
		 * picks one of them out of the owner's structures and sends the drone out beside it.
		 */
		TypeList<BuildingTypeClass const *> HSBuilding;

		// A house earns bounty only while it owns one of these, or always when the list is empty (Ares BountyEnablers).
		TypeList<BuildingTypeClass const *> BountyEnablers;

		// The minutes between the floating texts of a ProduceCashDisplay=yes structure; cash paid in between is shown with the next (Ares DisplayCreditsDelay).
		double DisplayCreditsDelay;

		// Whether bounty earned is shown where the victim died, for types that do not say (Ares BountyDisplay).
		bool IsBountyDisplay;

		// Phobos superweapon sidebar: whether a superweapon that does not say is listed in the column (SuperWeaponSidebar.AllowByDefault),
		// and the [GlobalControls] switches for the hotkeys that fire the first ten weapons and that hide or show the column.
		bool IsSuperBarAllowByDefault;
		bool IsSuperBarKeys;
		bool IsSuperBarToggleKey;

		// [Sidebar] PowerDelta.Force and HarvesterCounter.Force in the rules or a map's rule overrides: the counter shows whatever the player's option says.
		bool IsPowerDeltaForced;
		bool IsHarvesterCounterForced;

		// [Sidebar] SupportPowersTab in the rules or a map's rule overrides: 1 or 0 forces the support powers tab on or off, FORCE_NONE leaves it to uimd.ini and the player.
		int SupportPowersTabForce;

		// [Sidebar] CameoLabelPlates in the rules or a map's rule overrides: 1 or 0 forces the dark plates behind cameo labels on or off, FORCE_NONE leaves it to uimd.ini and the player.
		int CameoLabelPlatesForce;

		// [AudioVisual] AirstrikeRechargeCue in the rules or a map's rule overrides: 1 or 0 forces the airstrike recharge cue on or off,
		// FORCE_NONE leaves it to the player's AirstrikeRechargeCue option.
		int AirstrikeRechargeCueForce;

		// [AudioVisual] BlockedPlacementCross in the rules or a map's rule overrides: 1 or 0 forces the cross over blocked placement cells on or off,
		// FORCE_NONE leaves it to the player's BlockedPlacementCross option.
		int BlockedPlacementCrossForce;

		// [AudioVisual] KeepMoviesPlaying in the rules or a mod's overlay: 1 or 0 forces movies to play on, or to pause, when the window loses focus,
		// FORCE_NONE leaves it to the player's KeepMoviesPlaying option. Not kept in saved games: a movie is not part of a game's state, and
		// every mission reads the rules again.
		int KeepMoviesPlayingForce;

		// [AudioVisual] EffectsOverBuildings in the rules or a map's rule overrides: 1 or 0 forces effects on buildings to be drawn whole, or cut
		// as in the original game, FORCE_NONE leaves it to the player's EffectsOverBuildings option. Not kept in saved games: only drawing reads it,
		// and every mission reads the rules again.
		int EffectsOverBuildingsForce;

		// Whether players see the rank insignia of objects not allied with them, for types that do not say (Ares EnemyInsignia).
		bool IsEnemyInsignia;

		// Whether any type sets KeepAlive, which switches the short game defeat test to the KeepAlive rule.
		bool IsKeepAliveSet;

		/// Unused
		bool IsFreeMCV;

		/*
		 * If a cyborg damaged past half health may go berserk, then this flag will be true.
		 */
		bool IsBerzerkAllowed;

		/*
		 * This is the direction an aircraft parks facing when it is sitting idle on its
		 * helipad or airstrip.
		 */
		Dir256 PoseDir;

		/*
		 * This is the facing a DeployToLand vehicle turns to while it comes down, in steps of
		 * eight (0 is north, 1 northeast, 2 east and so on), stored as a 256-step direction.
		 */
		Dir256 DeployDir;

		/// Unused
		AnimTypeClass const * DropPodPuff;

		/*
		 * This is the number of game frames between advances of the marker animation
		 * drawn over a plotted waypoint path.
		 */
		int WaypointAnimationSpeed;

		/*
		 * These are the effects thrown off when an ammunition barrel explodes -- the blast
		 * animation, the voxel pieces flung out of it, and the smoke system left behind.
		 */
		AnimTypeClass const * BarrelExplode;
		TypeList<VoxelAnimTypeClass const *> BarrelDebris;
		ParticleSystemTypeClass const *BarrelParticle;

		/*
		 * This is how much of the way a radar event's box moves between its two colors
		 * each frame (0 - 1). The factor bounces off either end, so the event pulses.
		 */
		float RadarEventColorSpeed;

		/*
		 * This is the radius, expressed in radar pixels, that a radar event's box stops
		 * shrinking at. Once it is reached the box settles square and merely pulses.
		 */
		int RadarEventMinRadius;

		/*
		 * This is how many radar pixels a radar event's box closes in by each frame as it
		 * shrinks onto the cell it is flagging.
		 */
		float RadarEventSpeed;

		/*
		 * This is how fast a radar event's box spins, expressed in radians per frame. The
		 * spin decays to a third of this as the box settles onto its final angle.
		 */
		float RadarEventRotationSpeed;

		/*
		 * This is the number of game frames a radar blip spends in each phase of its flash,
		 * so a smaller value makes a flashing blip blink faster.
		 */
		int FlashFrameTime;

		/*
		 * This is how long, expressed in game frames, an object's radar blip flashes for
		 * after the object has been damaged. The blip is repainted every FlashFrameTime
		 * as this runs down, so the value is set to a multiple of it. Only the local
		 * player's own objects flash.
		 */
		int RadarCombatFlashTime;

		/*
		 * This is the greatest number of waypoints the player may drop into one path.
		 */
		int MaxWaypointPathLength;

		/*
		 * This is the animation of a wake spreading across water, played wherever a unit
		 * travels over water or something falls into it.
		 */
		AnimTypeClass const * Wake;

		// At the start of a scenario, one ore cell in OreTwinkleChance gets a looping OreTwinkle animation.
		AnimTypeClass const * OreTwinkle;

		// Plays instead of a weapon's explosion when an Iron Curtain turns the shot away.
		AnimTypeClass const * WeaponNullifyAnim;
		int OreTwinkleChance;

		/*
		 * This is the animation of a burning body, played when infantry that is not a dog
		 * is killed by a warhead that sets its victims alight.
		 */
		AnimTypeClass const * FlamingInfantry;

		/*
		 * These adjust an AI trigger's weight after it has run -- the first two are added
		 * on a success and on a failure, and the third scales how heavily its record of
		 * past attempts counts. The computer is thereby steered toward triggers that pay off.
		 */
		double AITriggerSuccessWeightDelta;
		double AITriggerFailureWeightDelta;
		double AITriggerTrackRecordCoefficient;

		/// Unused
		int VeinholeMonsterStrength;

		/*
		 * This is the greatest number of vein cells one veinhole monster may own. It also
		 * sizes the monster's node array and growth queue, so raising it costs memory.
		 */
		int MaxVeinholeGrowth;

		/*
		 * These are the intervals, expressed in game frames, between the passes in which a
		 * veinhole monster spreads its veins and, once dead, withdraws them. Each is
		 * jittered by up to half its length so neighboring veinholes do not pulse in step.
		 */
		int VeinholeGrowthRate;
		int VeinholeShrinkRate;

		/*
		 * This is the animation of the veins lashing out, played on a cell of solid veins
		 * that something vulnerable to them has walked onto.
		 */
		AnimTypeClass const * VeinAttack;

		/*
		 * This is the damage the veins inflict on every vulnerable object standing in them,
		 * applied every other game frame.
		 */
		int VeinDamage;

		/*
		 * This is the greatest number of objects that may be queued up behind the one a
		 * factory is currently building.
		 */
		int MaximumQueuedObjects;

		/*
		 * This is how far, expressed in cells, an aircraft lifts the fog of war beneath
		 * itself while a fog of war game is being played.
		 */
		int AircraftFogReveal;

		/*
		 * These are the overlays that the wood crate and the silver crate are drawn with.
		 * Which of the two a crate wears decides the powerup it yields in solo play, as
		 * listed by the WoodCrate and SilverCrate settings.
		 */
		OverlayTypeClass const * WoodCrateImg;
		OverlayTypeClass const * CrateImg;
		OverlayTypeClass const * WaterCrateImg;

		/*
		 * These are the landing animations for a drop pod, one per compass corner the pod
		 * may come down from, so the effect lines up with its approach.
		 */
		TypeList<AnimTypeClass const *> DropPod;

		/*
		 * These are the corpse animations left behind by infantry that has played out its
		 * death sequence. One is picked at random, and dogs leave none at all.
		 */
		TypeList<AnimTypeClass const *> DeadBodies;

		/*
		 * These are the animations of scrap metal thrown clear when something built of it
		 * is wrecked -- a vehicle, a bridge, or a building caught by the ion storm.
		 */
		TypeList<AnimTypeClass const *> MetallicDebris;

		/*
		 * These are the explosion animations set off along a bridge as it collapses. One is
		 * picked at random per span cell and jittered off center so the collapse does not
		 * look uniform.
		 */
		TypeList<AnimTypeClass const *> BridgeExplosions;

		/*
		 * These are the sound effect and the animation of earth being thrown up, played as
		 * a subterranean unit burrows into or back out of the ground.
		 */
		VocType DigSound;
		AnimTypeClass const * Dig;

		/*
		 * These are the animations played where an ion cannon shot lands -- the blast on the
		 * ground, which gives way to a splash over water, and the beam that comes down onto it.
		 */
		AnimTypeClass const * IonBlast;
		AnimTypeClass const * IonBeam;

		/*
		 * This is the animation played when infantry is blown apart rather than allowed to
		 * play out a death sequence, which is what becomes of cyborgs and jumpjet troops.
		 */
		AnimTypeClass const * InfantryExplode;

		/*
		 * The animations Yuri's Revenge plays for infantry killed by the warheads whose
		 * InfDeath is 6 (head pop), 7 (nuked), 8 (virus), 9 (mutate) and 10 (brute).
		 */
		AnimTypeClass const * InfantryHeadPop;
		AnimTypeClass const * InfantryNuked;
		AnimTypeClass const * InfantryVirus;
		AnimTypeClass const * InfantryMutate;
		AnimTypeClass const * InfantryBrute;

		// InfantryElectrocuted (Ares): the animation for a soldier killed by a warhead whose InfDeath is 5, or NULL for the
		// ELECTRO animation and then the second of [Animations].
		AnimTypeClass const * InfantryElectrocuted;

		/*
		 * This is the animation of a drop pod burning its way down through the atmosphere,
		 * played on the pod as it appears above the map.
		 */
		AnimTypeClass const * AtmosphereEntry;

		/*
		 * These list the buildings that satisfy each of the generic prerequisites, so a
		 * side may meet the power, factory, barracks, radar or tech requirement with
		 * whichever of its own structures fills that role.
		 */
		TypeList<int> PrerequisitePower;
		TypeList<int> PrerequisiteFactory;
		TypeList<int> PrerequisiteBarracks;
		TypeList<int> PrerequisiteRadar;
		TypeList<int> PrerequisiteTech;
		TypeList<int> PrerequisiteProc;

		// The vehicles that stand in for a refinery in a PROC prerequisite, such as the slave miner.
		TypeList<UnitTypeClass const *> PrerequisiteProcAlternate;

		// The groups [GenericPrerequisites] defines beyond the stock ones; entry N is group code STRUCT_G_CUSTOM - N.
		std::vector<GenericPrerequisiteClass> GenericPrerequisites;

		/*
		 * These are the sound effects of a gate rising to bar the way and lowering again to
		 * let a unit through.
		 */
		VocType GateUpSound;

		// Played for the player when a spy satellite starts showing the map, and when it stops.
		VocType SpySatActivationSound;
		VocType SpySatDeactivationSound;

		// Played where an object is ground up in a grinder.
		VocType EnterGrinderSound;
		VocType GateDownSound;

		/*
		 * This is the rate of turn of a jumpjet unit, expressed as 360/256ths of a rotation
		 * per game tick.
		 */
		int JumpjetTurnRate;

		/*
		 * This is the top travel speed of a jumpjet unit. The slower speeds it drops to as
		 * it closes on its destination are expressed as fractions of this.
		 */
		int JumpjetSpeed;

		/*
		 * This is how many leptons a jumpjet unit gains or loses in altitude each game
		 * tick while it is climbing toward or dropping to its cruise height.
		 */
		double JumpjetClimb;

		/*
		 * This is the altitude, expressed in leptons, that a jumpjet unit levels off at
		 * and travels at once it has finished climbing.
		 */
		int JumpjetCruiseHeight;

		/*
		 * This is how much speed a jumpjet unit picks up each game tick while working up
		 * to its travel speed. It sheds speed half again as fast as it gains it.
		 */
		double JumpjetAcceleration;

		/*
		 * This is the number of complete wobble cycles a jumpjet unit performs each
		 * second. It works with JumpjetWobbleDeviation to keep a hovering unit from
		 * appearing to hang motionless in the air.
		 */
		double JumpjetWobblesPerSecond;

		/*
		 * This is how far above and below its flight level, expressed in leptons, that a
		 * jumpjet unit drifts as it wobbles.
		 */
		int JumpjetWobbleDeviation;

		/*
		 * This list is read and saved, but the game ignores it. The distance within which
		 * a radar event blocks a later one of its kind is built in.
		 */
		TypeList<int> RadarEventSuppressionDistances;

		/*
		 * This list is read and saved, but the game ignores it. The frames a settled radar
		 * event stays drawn are built in.
		 */
		TypeList<int> RadarEventVisibilityDurations;

		/*
		 * This list is read and saved, but the game ignores it. The frames each radar event
		 * kind stays in play are built in.
		 */
		TypeList<int> RadarEventDurations;

		/*
		 * This is the damage the ion cannon inflicts at its point of impact. The computer
		 * also weighs a candidate target's strength against it when judging whether the
		 * shot would be a kill.
		 */
		int IonCannonDamage;

		/*
		 * This is the distance from a railgun beam, expressed in leptons, within which
		 * every object is damaged and not just the one that was aimed at.
		 */
		int RailgunDamageRadius;

		/*
		 * This is the tactical map zoom factor that a scripted zoom-in action pushes the
		 * camera to.
		 */
		double ZoomInFactor;

		/*
		 * This is the height, in map pixels, that a scripted scene shows when the scripted camera zoom is
		 * on. The map view zooms so that this many map pixels fill its height, and its width follows the
		 * screen's aspect ratio. Zero or less turns the scripted zoom off.
		 */
		int ScriptedCameraHeight;

		/*
		 * This is the height, in map pixels, that the main menu's background battle shows. The map view
		 * zooms so that this many map pixels fill its height on a screen of any size, and its width follows
		 * the screen's aspect ratio. Zero or less shows the map at the screen's own pixels.
		 */
		int MenuBattleViewHeight;

		/*
		 * This is the chance each frame that an object damaged below the ConditionRed
		 * health level throws off a spark.
		 */
		double ConditionRedSparkingProbability;

		/*
		 * This is the chance each frame that an object damaged below the ConditionYellow
		 * health level, but not yet below ConditionRed, throws off a spark.
		 */
		double ConditionYellowSparkingProbability;

		/*
		 * This is the damage inflicted when an explosion sets off the tiberium growing in
		 * a cell, which is what makes a tiberium field chain react.
		 */
		int TiberiumExplosionDamage;

		/// Unused
		int TiberiumStrength;

		/*
		 * The lowest production speed a power shortfall can leave a house with; build times are divided by the speed.
		 */
		double MinLowPowerProductionSpeed;

		/*
		 * The highest production speed a power shortfall can leave a house with, short of full power.
		 */
		double MaxLowPowerProductionSpeed;

		/*
		 * Scales the shortfall before it sets the production speed: 1 takes the shortfall as is.
		 */
		double LowPowerPenaltyModifier;

		/*
		 * Each factory of the appropriate kind past the first multiplies the build time by
		 * this. Zero or below grants no discount.
		 */
		double MultipleFactory;

		/*
		 * This caps how many factories count toward that discount. Zero leaves it uncapped.
		 */
		int MultipleFactoryCap;

		// The fewest frames between two all-cheer commands from this machine.
		int MaximumCheerRate;

		// If the attack cursor shows over an enemy disguised as one of the player's own objects, then this flag will be true.
		bool IsAttackCursorOnDisguise;

		/*
		 * This controls how widely a meteor impact deforms the terrain (0 - 4). Zero
		 * leaves the ground alone, one dents only the impact cell, and higher values
		 * spread the deformation out over the surrounding cells.
		 */
		int CraterLevel;

		/*
		 * This is the chance that a tree standing next to a burning one catches alight
		 * itself, which is what lets a blaze spread through woodland.
		 */
		double TreeFlammability;

		/// Unused
		double MissileSpeedVar;

		/*
		 * This is how far a homing missile's rate of turn is allowed to vary above and
		 * below its nominal value, which gives the missile its weaving flight path.
		 */
		double MissileROTVar;

		// A homing projectile with no target left detonates once it climbs this high above the ground.
		int MissileSafetyAltitude;

		/*
		 * A unit heading for a spot to shoot from drops the spot when its target is more than this many
		 * weapon ranges from it. A slave miner's slave heading home is sent again when its goal is more
		 * than this many cells from its miner.
		 */
		int ApproachTargetResetMultiplier;

		/*
		 * Pointer to the weapon that a descending drop pod strafes the ground with. If
		 * NULL, then the pod falls harmlessly.
		 */
		WeaponTypeClass const * DropPodWeapon;

		// DropPodTrailer (Ares): once set, the smoke a falling pod leaves in place of SMOKEY, also without a DropPodWeapon; NULL leaves none.
		bool IsDropPodTrailerSet;
		AnimTypeClass const * DropPodTrailer;

		/*
		 * This is the altitude, expressed in leptons, that a drop pod is created at above
		 * the cell it is to land on.
		 */
		int DropPodHeight;

		/*
		 * This is the slowest a drop pod may fall. A pod high in the air descends faster
		 * than this, but as it nears the ground its speed is held at this floor.
		 */
		int DropPodSpeed;

		/*
		 * This is the angle of descent, expressed in radians, that a drop pod falls at.
		 * It divides the pod's speed between forward and downward travel and fixes how
		 * far to one side of the landing cell the pod is released.
		 */
		double DropPodAngle;

		/*
		 * This scales the distance the tactical map travels with each scroll step, so the
		 * overall scrolling rate can be tuned without touching the inertia ramp.
		 */
		double ScrollMultiplier;

		/*
		 * This scales the rocking that a DirectRocker warhead gives the unit it strikes. The
		 * rocking force is the damage times this, divided by 100 and capped at 4.
		 */
		double DirectRockingCoefficient;

		/*
		 * This scales how fast a unit linked by a DirectRocker warhead settles back toward level
		 * while it is tipped less than 90 degrees. The settling is this times 0.002 radians a frame,
		 * so zero stops the settling and a tipped unit keeps tipping.
		 */
		float FallBackCoefficient;

		/*
		 * This is the strength of the highlight that a vehicle, infantry or building voxel
		 * takes from the viewer's direction. Zero or less turns the highlight off, and bullets
		 * and voxel animations never have one.
		 */
		double VoxelSpecularStrength;

		/*
		 * This is the number of palette rows per unit of a voxel's diffuse and highlight
		 * brightness. A face the light meets head-on reaches row VoxelShadeScale, and the
		 * highlight can take it past that. Rows above 31 clamp to 31, and a value at or below
		 * zero leaves every lit face at row 0.
		 */
		double VoxelShadeScale;

		/*
		 * When true, the highlight's viewer direction comes from the isometric view matrix on its
		 * own, instead of the matrix the voxel is drawn with. The light direction is unchanged.
		 */
		bool VoxelSpecularFromView;

		/*
		 * This is the chance that the crew of a destroyed vehicle bails out as an
		 * infantry survivor rather than dying with it.
		 */
		double CrewEscape;

		// Each soldier inside a garrisoned structure adds this much to the threat the structure poses.
		int ThreatPerOccupant;

		/*
		 * This is how much cost or strength must be destroyed to rock the screen by one
		 * shake, so a larger value means only the bigger explosions disturb the view.
		 */
		int ShakeScreen;

		/*
		 * This is the height, expressed in leptons, that a hovering unit rides above the
		 * ground. Falling below it adds lift in proportion to how far under it the unit
		 * has sunk.
		 */
		int HoverHeight;

		/*
		 * This is the period, expressed in minutes, of the slow vertical bob a hovering
		 * unit performs. Odd and even units are given slightly different periods so that
		 * a group of them does not bob in unison.
		 */
		double HoverBob;

		/*
		 * This scales the throttle of a hovering unit that is continuing in a straight
		 * line, letting it build up more speed than one that is weaving between cells.
		 */
		double HoverBoost;

		/*
		 * This is how long a hovering unit takes to work up to full throttle, expressed
		 * in minutes.
		 */
		double HoverAcceleration;

		/*
		 * This is how long a hovering unit takes to close its throttle again, expressed
		 * in minutes.
		 */
		double HoverBrake;

		/*
		 * This is the fraction of its vertical bounce that a hovering unit keeps from one
		 * game tick to the next, which settles it instead of letting it oscillate.
		 */
		double HoverDampen;

		/*
		 * This is how long a factory waits, expressed in minutes, before trying again to
		 * send out a completed object whose exit was temporarily blocked.
		 */
		double PlacementDelay;

		/// Unused
		TypeList<VoxelAnimTypeClass const *> ExplosiveVoxelDebris;
		VoxelAnimTypeClass const * TireVoxelDebris;
		VoxelAnimTypeClass const * ScrapVoxelDebris;
		int BridgeVoxelMax;

		/*
		 * This is the number of steps a cloaking device takes to fade an object fully out
		 * of sight. The stage reached is scaled against it to pick how solid the object
		 * still appears.
		 */
		int CloakingStages;

		/*
		 * This is the radius, expressed in cells, of the map that a reveal-around-waypoint
		 * trigger action uncovers.
		 */
		int RevealTriggerRadius;

		/*
		 * This is the weight a vehicle must reach before it cracks the ice it drives
		 * over. Cracked ice stays passable until it freezes solid again.
		 */
		double IceCrackingWeight;

		/*
		 * This is the weight at which a vehicle breaks clean through the ice instead of
		 * merely cracking it, sinking and taking itself out of the game.
		 */
		double IceBreakingWeight;

		// A destroyed ship at least this heavy sinks instead of vanishing.
		double ShipSinkingWeight;

		// Lets a SubjectToWalls shot fly through walls owned by its owner's allies.
		bool IsAlliedWallTransparency;

		// AlliedSolidTransparency (Ares): a SubjectToBuildings shot flies through solid buildings its owner's allies own.
		bool IsAlliedSolidTransparency;
		// Set by MissileLaunchHoldsMove: a spawner's move waits while a missile it launched is on its pad or taking off.
		bool IsMissileLaunchHoldsMove;

		// The fastest a falling object drops, in leptons a frame (negative), with and without a parachute.
		int ParachuteMaxFallRate;
		int NoParachuteMaxFallRate;

		/*
		 * These are the sound effects that cracking ice may play, one of which is picked
		 * at random each time a cell cracks.
		 */
		TypeList<int> IceCrackSounds;

		/*
		 * This controls whether ground lying against the back of a cliff is treated as
		 * impassable rock. Zero leaves it alone and a value of two converts its land
		 * type, which keeps units out of the unreachable strip behind a cliff face.
		 */
		signed char CliffBackImpassability;

		/*
		 * This is the multiple of its own cost that an object must destroy in order to
		 * earn one full point of experience toward promotion.
		 */
		double VeteranRatio;

		/*
		 * This is the fraction of extra firepower granted to an object that has earned
		 * the combat ability, so a value of one doubles the damage it deals.
		 */
		double VeteranCombat;

		// VeteranCritChance (Phobos): the critical hit chance multiplier of an object with the CRITCHANCE ability, for
		// types that do not set their own.
		double VeteranCritChance;

		/*
		 * This is the fraction of extra speed granted to an object that has earned the
		 * faster movement ability.
		 */
		double VeteranSpeed;

		/*
		 * This is the fraction of extra sight range granted to an object that has earned
		 * the scouting ability.
		 */
		double VeteranSight;

		/*
		 * This is the fraction by which incoming damage is divided down for an object
		 * that has earned the armor ability, so a value of one halves what it takes.
		 */
		double VeteranArmor;

		/*
		 * This is the fraction by which the reload delay is divided down for an object
		 * that has earned the rate of fire ability.
		 */
		double VeteranROF;

		/*
		 * This is the ceiling on the experience an object may accumulate, which fixes the
		 * highest rank it can ever be promoted to.
		 */
		double VeteranCap;

		/*
		 * This is the sound effect played as an object cloaks or reappears.
		 */
		VocType CloakSound;

		// The sound played as an object decloaks, and whether [AudioVisual] DecloakSound sets it; when not, CloakSound plays (Ares DecloakSound).
		VocType DecloakSound;
		bool IsDecloakSoundSet;

		/*
		 * This is the sound effect played when a building or unit is sold back for a
		 * refund.
		 */
		VocType SellSound;

		/*
		 * This is the sound effect played when a game a player is watching in the lobby
		 * is closed off, either by its host or because play has started.
		 */
		VocType GameClosed;

		/*
		 * This is the sound effect played when a message arrives from another player.
		 */
		VocType IncomingMessage;

		/*
		 * This is the sound effect played when a network or system error is reported to
		 * the player.
		 */
		VocType SystemError;

		/*
		 * This is the sound effect played when the host alters the game options in a
		 * multiplayer setup dialog.
		 */
		VocType OptionsChanged;

		/*
		 * This is the sound effect played when a newly formed game appears in the lobby's
		 * list of games waiting for players.
		 */
		VocType GameForming;

		/*
		 * This is the sound effect played when another player leaves the game or channel.
		 */
		VocType PlayerLeft;

		/*
		 * This is the sound effect played when another player joins the game or channel.
		 */
		VocType PlayerJoined;

		/// Unused
		VocType Construction;

		/*
		 * These are the two sound effects the credit counter ticks with -- the first as
		 * the total climbs and the second as it falls.
		 */
		TypeList<int> CreditTicks;

		/*
		 * This is the sound effect played as a building crumbles when it is destroyed, unless
		 * its type names a DieSound of its own.
		 */
		VocType BuildingDieSound;

		/*
		 * This is the sound effect played as a newly completed building is placed onto
		 * the map from the sidebar.
		 */
		VocType BuildingSlam;

		/*
		 * This is the sound effect played when the radar map comes online.
		 */
		VocType RadarOn;

		/*
		 * This is the sound effect played when the radar map goes offline.
		 */
		VocType RadarOff;

		/*
		 * This is the sound effect used to scold the player for an order that cannot be
		 * carried out, such as repairing a building that is already at full strength.
		 */
		VocType ScoldSound;

		/*
		 * This is the sound effect played when the player clicks a sidebar repair or
		 * sell button, from [AudioVisual] GUIMainButtonSound=.
		 */
		VocType GUIMainButtonSound;

		// The alarm heard with the base and ally under attack warnings (BaseUnderAttackSound=).
		VocType BaseUnderAttackSound;

		/*
		 * This is the sound effect played when the player clicks a sidebar tab, or a
		 * scroll arrow that moves the strip, from [AudioVisual] GUITabSound=.
		 */
		VocType GUITabSound;

		// The click of a sidebar picture that orders, holds, cancels or places something (GUIBuildSound=).
		VocType GUIBuildSound;

		/*
		 * This is the sound effect played as a defensive structure charges its turret
		 * before it fires.
		 */
		VocType TeslaCharge;

		/// Unused
		VocType TeslaZap;

		/*
		 * This is the general purpose click, used to acknowledge a button press or an
		 * order that was accepted.
		 */
		VocType GenericClick;

		/*
		 * This is the general purpose beep. The options dialog plays it through each of
		 * the volume sliders so that the player can hear the level being set.
		 */
		VocType GenericBeep;

		/*
		 * The sounds played when planning mode starts and when it ends. Ending it commits
		 * the queued plans. AddPlanningModeCommandSound plays for the local player when a
		 * planned order is queued.
		 */
		VocType StartPlanningModeSound;
		VocType EndPlanningModeSound;

		/*
		 * The sound played for the player who places a beacon in a multiplayer game.
		 */
		VocType PlaceBeaconSound;
		VocType AddPlanningModeCommandSound;

		/*
		 * This is the sound effect played when a building takes a hit heavy enough to
		 * knock it down to half strength, and again when it takes a major one.
		 */
		VocType BlowupSound;

		/*
		 * This is the sound effect played when a crate heals up the player's whole base.
		 */
		VocType HealCrateSound;

		/*
		 * This is the sound effect played when the parachute of an air dropped object
		 * opens.
		 */
		VocType ChuteSound;

		/*
		 * This is the sound effect played when the player orders the current selection to
		 * stop.
		 */
		VocType StopSound;

		/*
		 * This is the sound effect played when the player orders the current selection to
		 * guard.
		 */
		VocType GuardSound;

		// Played when one of the player's objects becomes a veteran or elite.
		VocType UpgradeVeteranSound;
		VocType UpgradeEliteSound;

		// How many frames an object that has just become elite flashes.
		int EliteFlashTimer;

		// VeteranFlashTimer (Ares): how many frames an object that has just become a veteran flashes.
		int VeteranFlashTimer;

		// IronCurtainFlash (Ares): whether a hit on an Iron Curtained or force-shielded object makes a flash over it.
		bool IsIronCurtainFlash;

		// Frames per second below which detail-gated animations are skipped (DetailMinFrameRateNormal=).
		int DetailMinFrameRateNormal;

		// Frames per second above that minimum the rate must regain before those animations return (DetailBufferZoneWidth=).
		int DetailBufferZoneWidth;

		// Played when the player garrisons a structure, and when the player's garrison empties.
		VocType BuildingGarrisonedSound;
		VocType BuildingAbandonedSound;

		// Played where an engineer restores a structure (BuildingRepairedSound=).
		VocType BuildingRepairedSound;

		/*
		 * This is the sound effect played when the player orders the current selection to
		 * scatter.
		 */
		VocType ScatterSound;

		/*
		 * This is the sound effect played when the player orders the current selection to
		 * deploy.
		 */
		VocType DeploySound;

		/// <summary>The sound played when a house's soldiers all cheer.</summary>
		VocType CheerSound;

		/*
		 * This is the sound effect played when an ion storm throws down a lightning bolt.
		 */
		VocType LightningSound;

		// Played as a vehicle starts to sink when its type sets no SinkingSound.
		VocType SinkingSound;

		// Played at a bridge repair hut when an engineer repairs its bridge.
		VocType RepairBridgeSound;

		// The voice an IFV answers an order to repair with.
		VocType VoiceIFVRepair;

		/*
		 * These are the rates at which a house short of power was meant to build, at its
		 * worst and at its best, expressed as a fraction of its full build speed.
		 */
		double WorstLowPowerBuildRateCoefficient;
		double BestLowPowerBuildRateCoefficient;

		/*
		 * This scales the time taken to build a wall section, letting walls go up faster
		 * than their cost alone would allow for.
		 */
		double WallBuildSpeedCoefficient;

		/*
		 * This is how much longer a charge and drain superweapon runs for than it took to
		 * charge. The time remaining is scaled up by it when the weapon is switched on
		 * and scaled back down again when it is switched off.
		 */
		double ChargeToDrainRatio;

		/*
		 * This converts damage soaked up by an active firestorm wall into drain time
		 * taken off the firestorm superweapon, so holding the shield up under heavy fire
		 * exhausts it sooner.
		 */
		double DamageToFirestormDamageCoefficient;

		/*
		 * This scales the speed of a tracked vehicle that is climbing to a higher cell.
		 */
		double TrackedUphill;

		/*
		 * This scales the speed of a tracked vehicle that is descending to a lower cell.
		 */
		double TrackedDownhill;

		/*
		 * This scales the speed of a wheeled vehicle that is climbing to a higher cell.
		 */
		double WheeledUphill;

		/*
		 * This scales the speed of a wheeled vehicle that is descending to a lower cell.
		 */
		double WheeledDownhill;

		/*
		 * This is the limit, expressed in leptons, on how far from its building a
		 * spotlight beam may roam. It anchors the arc the beam rotates about, and the
		 * beam's travel out from SpotlightLocationRadius is graded into ten sweep stages.
		 */
		int SpotlightMovementRadius;

		/*
		 * This is the distance ahead of its building, expressed in leptons, that a
		 * spotlight aims at. A target that strays beyond this range is given up on.
		 */
		int SpotlightLocationRadius;

		/*
		 * This is the fastest a spotlight may sweep. Its acceleration is clamped so that
		 * the sweep never builds up beyond this rate.
		 */
		double SpotlightSpeed;

		/*
		 * This is how quickly a sweeping spotlight gathers and loses speed, which keeps
		 * it from snapping to a stop at the end of each sweep.
		 */
		double SpotlightAcceleration;

		/*
		 * This is the width of the arc a sweeping spotlight covers before it reverses
		 * and sweeps back the other way.
		 */
		double SpotlightAngle;

		/*
		 * This is added to a spotlight's own radius to get the size of the pool of light
		 * it casts on the ground.
		 */
		int SpotlightRadius;

		/*
		 * This is the direction the wind blows, which drifts smoke and gas particles
		 * sideways as they rise.
		 */
		FacingType WindDirection;

		/// Unused
		LEPTON CameraRange;

		/*
		 * This is the cruising altitude, expressed in leptons, used by anything that
		 * flies without an altitude of its own.
		 */
		int FlightLevel;

		/*
		 * This is the sound of a building slamming down into place as it is deployed.
		 */
		VocType BuildingDrop;

		/// Unused
		TypeList<SmudgeTypeClass const *> Scorches;
		TypeList<SmudgeTypeClass const *> Scorches1;
		TypeList<SmudgeTypeClass const *> Scorches2;
		TypeList<SmudgeTypeClass const *> Scorches3;
		TypeList<SmudgeTypeClass const *> Scorches4;
		TypeList<SmudgeTypeClass const *> Craters;

		/*
		 * These are the service depots that units and aircraft dock with in order to be
		 * repaired or sold back.
		 */
		TypeList<BuildingTypeClass const *> RepairBay;

		/*
		 * These are the gate buildings for each side. The first of each pair closes an
		 * east-west wall and the second a north-south one.
		 */
		BuildingTypeClass const * GDIGateOne;
		BuildingTypeClass const * GDIGateTwo;
		BuildingTypeClass const * NodGateOne;
		BuildingTypeClass const * NodGateTwo;

		/*
		 * This is the wall tower, recognized specially so that it stitches itself into
		 * the neighboring wall segments and so that upgrading one rotates its turret.
		 */
		BuildingTypeClass const * WallTower;

		/*
		 * These are the power structures the computer chooses between when it needs more
		 * power, and the set its base rebuilding logic recognizes as a power plant.
		 */
		BuildingTypeClass const * GDIPowerPlant;
		BuildingTypeClass const * GDIPowerTurbine;
		BuildingTypeClass const * NodRegularPower;
		BuildingTypeClass const * NodAdvancedPower;
		BuildingTypeClass const * ThirdPowerPlant;

		/*
		 * This is the building that raises the firestorm wall, recognized specially so
		 * that the wall logic can find every generator a house owns.
		 */
		BuildingTypeClass const * GDIFirestormGenerator;

		/*
		 * These are the hunter seeker units each side sends out when its hunter seeker
		 * control is fired.
		 */
		UnitTypeClass const * GDIHunterSeeker;
		UnitTypeClass const * NodHunterSeeker;

		/*
		 * These name the buildings that fill each role in the computer's base, in its
		 * order of preference. The first entry it may own is the one it queues up.
		 * BuildTech is the exception -- it is never built from, and serves only to name
		 * the building that satisfies a generic tech prerequisite.
		 */
		TypeList<BuildingTypeClass const *> BuildConst;
		TypeList<BuildingTypeClass const *> BuildPower;
		TypeList<BuildingTypeClass const *> BuildRefinery;
		TypeList<BuildingTypeClass const *> Shipyard;
		TypeList<BuildingTypeClass const *> BuildBarracks;
		TypeList<BuildingTypeClass const *> BuildTech;
		TypeList<BuildingTypeClass const *> BuildWeapons;

		/// Unused
		TypeList<BuildingTypeClass const *> BuildDefense;
		TypeList<BuildingTypeClass const *> BuildPDefense;
		TypeList<BuildingTypeClass const *> BuildAA;

		// The defenses a computer house of each side chooses from when it plans its base.
		TypeList<BuildingTypeClass const *> AlliedBaseDefenses;
		TypeList<BuildingTypeClass const *> SovietBaseDefenses;
		TypeList<BuildingTypeClass const *> ThirdBaseDefenses;

		// The tunnel networks [TunnelTypes] lists, in their order there (Ares).
		std::vector<TunnelTypeStruct> TunnelTypes;

		// [AI] AIForcePredictionFudge: Yuri's Revenge reads and saves these numbers and nothing uses them.
		std::vector<int> AIForcePredictionFudge;

		// Base defenses a computer house of each side plans, per difficulty slot. A side with no
		// list plans its defenses by cost instead.
		TypeList<int> AlliedBaseDefenseCounts;
		TypeList<int> SovietBaseDefenseCounts;
		TypeList<int> ThirdBaseDefenseCounts;

		// Extra refineries a planned base gets, per difficulty slot, when the house can build a
		// harvester; one fewer than AISlaveMinerNumber when it cannot.
		TypeList<int> AIExtraRefineries;
		TypeList<int> AISlaveMinerNumber;
		// Frames after the house last took damage during which a lost structure waits, unless it is armed
		// or a power plant (HouseClass::Can_Replace_Node decides the other cases).
		int AIRestrictReplaceTime;

		// Failed placements a computer structure may make before its base node is dropped. A node is
		// dropped on the failure after this count, outside campaign games.
		int MaximumBuildingPlacementFailures;

		// The percent chance, per difficulty slot, that a computer house rings a protected structure with
		// walls instead of placing the base defense at its turn.
		TypeList<int> AIPickWallDefensePercent;

		// The ore gatherers a computer house keeps for each refinery it owns, per difficulty slot.
		TypeList<int> HarvestersPerRefinery;

		// How many cells from a base center a team gathers before an attack or after one.
		int AISafeDistance;

		// How many cells from its own base center a team gathers on a Gather at Base line (Ares AIFriendlyDistance).
		// NO_FRIENDLY_DISTANCE while unset, which means AISafeDistance.
		static constexpr int NO_FRIENDLY_DISTANCE = INT_MIN;
		int AIFriendlyDistance;
		int Friendly_Distance(void) const {return(AIFriendlyDistance == NO_FRIENDLY_DISTANCE ? AISafeDistance : AIFriendlyDistance);}

		// The share of delivered ore each ore purifier adds, and the purifiers each skirmish
		// computer house counts as having, per difficulty slot.
		double PurifierBonus;
		TypeList<int> AIVirtualPurifiers;

		// How many frames a spy cuts a house's power for, and the share of its money a spy steals.
		int SpyPowerBlackout;
		double SpyMoneyStealPercent;

		// How often, and by how much per InfantryGainSelfHeal or UnitsGainSelfHeal point, a
		// house's hospitals and machine shops mend its infantry and vehicles.
		int SelfHealInfantryFrames;
		int SelfHealInfantryAmount;
		int SelfHealUnitFrames;
		int SelfHealUnitAmount;
		TypeList<BuildingTypeClass const *> BuildHelipad;

		/*
		 * These are the buildings that give the computer a radar, in its order of
		 * preference. The first one it may own is the one it queues up.
		 */
		TypeList<BuildingTypeClass const *> BuildRadar;

		/*
		 * These are the wall buildings the computer uses when it walls in its base. The
		 * first one it is allowed to own is the one it builds.
		 */
		TypeList<BuildingTypeClass const *> ConcreteWalls;

		/*
		 * These are the gate buildings the computer will fit into a wall it is laying,
		 * one list for each orientation.
		 */
		TypeList<BuildingTypeClass const *> NSGates;
		TypeList<BuildingTypeClass const *> EWGates;

		/*
		 * These give the number of wall segments a GDI computer house will lay -- the
		 * base count plus the coefficient scaled by the difficulty level.
		 */
		double GDIWallDefense;
		double GDIWallDefenseCoefficient;

		/*
		 * These are the fractions of its base's cost that a Nod or a GDI computer house
		 * wants to have invested in base defenses.
		 */
		double NodBaseDefenseCoefficient;
		double GDIBaseDefenseCoefficient;

		/*
		 * This scales how much defense the computer wants in answer to a threat -- an
		 * enemy's risk value is multiplied by it to get the defense worth building.
		 */
		int ComputerBaseDefenseResponse;

		/*
		 * If a computer house is allowed to see through a disguise when it scans for a
		 * target, then this flag will be true. A house a player controls never does.
		 */
		bool AIDetectDisguise;

		// A Short Game fire sale keeps one structure while the house's forces count at least the threshold.
		int FireSaleKeepThreshold;
		int FireSaleStructureWeight;

		/*
		 * This caps the anti-air, anti-armor and anti-infantry ratings worked out for a
		 * base defense, so one exceptional weapon cannot dominate the computer's choice.
		 */
		int MaximumBaseDefenseValue;

		/*
		 * These are the units that deploy into a construction yard -- the MCVs, one per
		 * country where a rules set gives each its own. A house with neither a base nor one
		 * of these has lost.
		 */
		TypeList<UnitTypeClass const *> BaseUnit;

		/*
		 * These are the unit types that count as harvesters, listed so that the game can
		 * recognize one without asking every type whether it harvests. The whole list is
		 * searched when recognizing a harvester, but only the first entry is ever built,
		 * so the computer will never produce any of the others.
		 */
		TypeList<UnitTypeClass const *> HarvesterUnit;

		/*
		 * These are the aircraft that come with the helipad and the airfield that dock
		 * them, unless the IsSeparate flag says they must be bought separately.
		 */
		TypeList<AircraftTypeClass const *> PadAircraft;

		// The items a tech secret lab can draw when a skirmish or network game starts, read as one list in this order.
		TypeList<InfantryTypeClass const *> SecretInfantry;
		TypeList<UnitTypeClass const *> SecretUnits;
		TypeList<BuildingTypeClass const *> SecretBuildings;

		// The structures a random map places for the neutral house ([AI] NeutralTechBuildings=).
		TypeList<BuildingTypeClass const *> NeutralTechBuildings;

		/*
		 * These are the animations of a burning building, ordered from the smallest
		 * flame to the largest. The smaller ones are chosen far more often, and the
		 * largest only for a building big enough to warrant it. Three are expected, since
		 * the first three are picked by index and any beyond them are never used.
		 */
		TypeList<AnimTypeClass const *> OnFire;

		/*
		 * These are the animations of a burning tree. One of the first two is picked at
		 * random whenever a wooden terrain object catches fire.
		 */
		TypeList<AnimTypeClass const *> TreeFire;

		/// Unused
		AnimTypeClass const * Smoke1;
		AnimTypeClass const * Smoke2;

		/*
		 * These are the animations drawn on the firestorm generator itself -- one while
		 * its wall is up, the other while the generator merely sits charged and idle.
		 */
		AnimTypeClass const * FirestormActiveAnim;
		AnimTypeClass const * FirestormIdleAnim;

		/*
		 * These are the animations played over whatever a rising firestorm wall
		 * destroys -- one for an aircraft, the other for a ground object.
		 */
		AnimTypeClass const * FirestormAirAnim;
		AnimTypeClass const * FirestormGroundAnim;

		/*
		 * This is the animation flashed on the destination cell when the player orders
		 * a unit to move there.
		 */
		AnimTypeClass const * MoveFlash;

		// The marker drawn over an object hidden behind a building; without one, brackets are drawn instead.
		AnimTypeClass const * Behind;

		/*
		 * These are the parachutes used when something is dropped from the air -- one
		 * for falling ordnance, the other for a parachuting object.
		 */
		AnimTypeClass const * BombParachute;
		AnimTypeClass const * Parachute;

		// A gattling structure out of its attack mission spins down once this many frames, plus five, pass without a shot.
		int GuardAreaTargetingDelay;

		// Frames between an OpportunityFire object's scans for targets while it moves.
		int NormalTargetingDelay;

		// Whether a warhead section read again without Verses=, such as a map's override, keeps its earlier Verses.
		bool IsKeepWarheadVerses;
		bool IsKeepWarheadVersesSet;

		// Whether an EMEffect=yes warhead without EMP.Duration makes a stock pulse that stuns for its damage in frames.
		bool IsEMEffectPulse;
		bool IsEMEffectPulseSet;

		// Whether a Move to Cell team script line reads its cell as 1000 * Y + X on a map with NewINIFormat 4 or higher.
		bool IsMoveToCellWide;
		bool IsMoveToCellWideSet;

		/*
		 * The structure type whose towers charge each other before firing, the percent of extra
		 * damage each supporting tower adds, how many may support one shot, the frames a
		 * supporting tower then rests, and the frames its support beam shows.
		 */
		BuildingTypeClass const * PrismType;
		int PrismSupportModifier;
		int PrismSupportMax;
		int PrismSupportDelay;
		int PrismSupportDuration;

		// The share of each supporter's modifier an Ares prism network adds, in percent (OpenYR key PrismSupportScale).
		int PrismSupportScale;

		/*
		 * These are the water splash animations, ordered from the smallest to the
		 * largest. Which one appears depends on how much damage struck the water.
		 */
		TypeList<AnimTypeClass const *> SplashList;

		// The terrain a DisguiseWhenStill vehicle picks its look from, and how long an enemy soldier beside it spoils the disguise.
		TypeList<TerrainTypeClass const *> DefaultMirageDisguises;
		int InfantryBlinkDisguiseTime;

		// Per side (Allied, Soviet, Third), the percent of a DisguiseWhenStill vehicle's blink that a computer house can see through.
		TypeList<int> DisabledDisguiseDetectionPercent;

		/*
		 * These are the fires left burning where something has been destroyed. The
		 * larger one is used for the fiercer blazes.
		 */
		AnimTypeClass const * SmallFire;
		AnimTypeClass const * LargeFire;

		/*
		 * When true, Flamer and Scorch animations light fires from SmallFire and LargeFire at their
		 * middle frame. Yuri's Revenge lights none, so this is false by default.
		 */
		bool IsAnimationFires;

		/*
		 * When true, an animation of the type named RING1 is drawn as an expanding glow on the ground
		 * instead of its shape. Yuri's Revenge draws the glow only when Direct3D is usable, which in
		 * the shipped game it never is, so this is false by default.
		 */
		bool IsRing1Glow;

		/*
		 * When true, a structure whose body animation stage reaches the shadow half of its image draws
		 * its idle body frame instead, as BuildingClass::Body_Frame explains. When false, it draws the
		 * shadow frame, which is what gamemd's clamp produces. True by default. Read only for drawing,
		 * so it is neither saved nor part of the checksum.
		 */
		bool IsBodyFrameFromIdle;

		/// Unused
		InfantryTypeClass const * Paratrooper;

		/*
		 * This is the infantry type a disguised infantryman masquerades as, supplying
		 * both the name and the artwork an enemy player sees.
		 */
		InfantryTypeClass const * Disguise;

		// The soldier a PermaDisguise spy of an Allied, Soviet or third-side house always looks like.
		InfantryTypeClass const * AlliedDisguise;
		InfantryTypeClass const * SovietDisguise;
		InfantryTypeClass const * ThirdDisguise;

		/*
		 * This is the survivor that emerges from a neutral or civilian object, and
		 * occasionally from an armed one as well.
		 */
		InfantryTypeClass const * Technician;

		/*
		 * This is the survivor that sometimes emerges from a building which itself
		 * produces buildings, in place of the usual crew.
		 */
		InfantryTypeClass const * Engineer;

		/// Unused
		InfantryTypeClass const * Pilot;

		/*
		 * These are the infantry types that emerge as the survivors of a destroyed object owned by
		 * a house of the first, second or third side, unless something more specific applies.
		 */
		InfantryTypeClass const * AlliedCrew;
		InfantryTypeClass const * SovietCrew;
		InfantryTypeClass const * ThirdCrew;

		/*
		 * This is the warhead a napalm crate burns its surroundings with.
		 */
		WarheadTypeClass const * FlameDamage;

		/*
		 * This is the warhead an attached fire animation damages the object it is
		 * burning with.
		 */
		WarheadTypeClass const * FlameDamage2;

		/*
		 * This is the warhead the atom bomb's blast damages with.
		 */
		WarheadTypeClass const * NukeWarhead;

		/// Unused
		BulletTypeClass const * NukeProjectile;
		BulletTypeClass const * NukeDown;
		WarheadTypeClass const * EMPulseWarhead;
		BulletTypeClass const * EMPulseProjectile;

		/*
		 * This is the warhead for demolition damage -- a planted charge, an exploding
		 * Tiberium crystal, and the like.
		 */
		WarheadTypeClass const * C4Warhead;

		/*
		 * This is the warhead a vehicle that a locomotor let go of in the air hits things
		 * with when it comes down on them.
		 */
		WarheadTypeClass const * CrushWarhead;

		/*
		 * A vehicle that a locomotor lets go of and that lands where it cannot stand explodes for its
		 * strength times this factor, from its current strength when CurrentStrengthDamage is set and
		 * from its full strength otherwise.
		 */
		double FallingDamageMultiplier;
		bool CurrentStrengthDamage;

		// The warheads V3 rockets and Dreadnought and Boomer missiles explode with, normal and elite.
		// A drained refinery's owner pays DrainMoneyAmount every DrainMoneyFrameDelay frames to the drainer's owner,
		// and the drainer shows DrainAnimationType while it drains.
		int DrainMoneyFrameDelay;
		int DrainMoneyAmount;
		AnimTypeClass const * DrainAnimationType;

		WarheadTypeClass const * V3Warhead;
		WarheadTypeClass const * V3EliteWarhead;
		WarheadTypeClass const * DMislWarhead;
		WarheadTypeClass const * DMislEliteWarhead;
		WarheadTypeClass const * CMislWarhead;
		WarheadTypeClass const * CMislEliteWarhead;

		// How a spawned missile type flies, read from the [General] keys named by its prefix.
		struct RocketTypeStruct {
			int PauseFrames = 0;
			int TiltFrames = 60;
			float PitchInitial = 0.0f;
			float PitchFinal = 1.0f;
			float TurnRate = 0.05f;
			int RaiseRate = 1;
			float Acceleration = 0.4f;
			int Altitude = 768;
			int Damage = 1000;
			int EliteDamage = 1000;
			int BodyLength = 256;
			bool IsLazyCurve = true;
			AircraftTypeClass * Type = nullptr;

			void Read(CCINIClass const & ini, char const * section, char const * prefix);
			void Serialize(SaveStreamClass & stream);
		};
		// The defaults of each kind are gamemd's (RulesClass::RulesClass, 0x665650): the struct's own are the V3 rocket's.
		RocketTypeStruct V3Rocket;
		RocketTypeStruct DMisl{.PauseFrames = 10, .BodyLength = 128, .IsLazyCurve = false};
		RocketTypeStruct CMisl{.PauseFrames = 10, .TiltFrames = 30, .PitchInitial = 1.0f, .TurnRate = 1.0f, .Acceleration = 0.6f,
			.Damage = 500, .EliteDamage = 500, .BodyLength = 128, .IsLazyCurve = false};

		// The rocket settings for a missile type, or nothing when it is none of the three.
		RocketTypeStruct const * Rocket_Of(AircraftTypeClass const * type) const;

		// The warhead a missile of this type detonates with, the elite one when its launcher was elite. A type that is
		// neither V3 nor CMisl gets the DMisl warhead.
		WarheadTypeClass const * Rocket_Warhead(AircraftTypeClass const * type, bool elite) const;

		/*
		 * This is the warhead an Ion Cannon strike damages with. It always destroys a
		 * wall or a bridge outright rather than rolling for it.
		 */
		WarheadTypeClass const * IonCannonWarhead;

		/*
		 * This is the warhead that destroys whatever is caught in a firestorm wall as
		 * the wall comes up.
		 */
		WarheadTypeClass const * FirestormWarhead;

		/*
		 * This is the warhead the vein tendrils growing out of a veinhole attack with.
		 */
		WarheadTypeClass const * VeinholeWarhead;

		/*
		 * This is the warhead an ion storm's lightning bolts damage with.
		 */
		WarheadTypeClass const * IonStormWarhead;

		/*
		 * This is the terrain type that supplies a veinhole monster's artwork and
		 * strength.
		 */
		TerrainTypeClass const * VeinholeTypeClass;

		/// Unused
		ParticleSystemTypeClass const * DefaultLargeGreySmokeSystem;
		ParticleSystemTypeClass const * DefaultSmallGreySmokeSystem;
		ParticleSystemTypeClass const * DefaultSparkSystem;
		ParticleSystemTypeClass const * DefaultLargeRedSmokeSystem;
		ParticleSystemTypeClass const * DefaultSmallRedSmokeSystem;
		ParticleSystemTypeClass const * DefaultDebrisSmokeSystem;
		ParticleSystemTypeClass const * DefaultFireStreamSystem;

		/*
		 * This is the particle system spawned where a firestorm wall consumes a unit
		 * or an aircraft.
		 */
		ParticleSystemTypeClass const * DefaultFirestormExplosionSystem;

		/// Unused
		ParticleSystemTypeClass const * DefaultTestParticleSystem;
		ParticleSystemTypeClass const * DefaultRepairParticleSystem;

		/*
		 * These are the threat weights a techno type falls back on when it declares no
		 * target-selection coefficients of its own.
		 */
		double MyEffectivenessCoefficientDefault;
		double TargetEffectivenessCoefficientDefault;
		double TargetSpecialThreatCoefficientDefault;
		double TargetStrengthCoefficientDefault;
		double TargetDistanceCoefficientDefault;

		/*
		 * These are the threat weights used by a house whose threat rating node is not
		 * active, standing in for the per-type coefficients a smarter house reads.
		 */
		double DumbMyEffectivenessCoefficient;
		double DumbTargetEffectivenessCoefficient;
		double DumbTargetSpecialThreatCoefficient;
		double DumbTargetStrengthCoefficient;
		double DumbTargetDistanceCoefficient;

		/*
		 * This is added to a target's threat rating when it belongs to the house this
		 * one has singled out as its enemy, biasing target selection toward that foe.
		 */
		double EnemyHouseThreatBonus;

		/*
		 * These are the distances at which a hunter seeker detonates on its target and
		 * at which it begins the dive toward it.
		 */
		int HunterSeekerDetonateProximity;
		int HunterSeekerDescendProximity;

		/*
		 * These are the rates a hunter seeker dives and climbs at, expressed in leptons
		 * per frame. The emerge speed applies while it is still leaving its building.
		 */
		int HunterSeekerDescentSpeed;
		int HunterSeekerAscentSpeed;
		int HunterSeekerEmergeSpeed;

		/*
		**	This specifies the turbo boost speed for missiles when they are fired upon
		**	aircraft and the weapon is specified as having a turbo boost bonus.
		*/
		double TurboBoost;

		/*
		**	This specifies the average number of minutes between each computer attack.
		*/
		double AttackInterval;

		/*
		**	This specifies the average minutes delay before the computer will begin
		**	its first attack upon the player. The duration is also modified by the
		**	difficulty level.
		*/
		double AttackDelay;

		/*
		**	If the power ratio falls below this percentage, then a power emergency is
		**	in effect. At such times, the computer might decide to sell off some
		**	power hungry buildings in order to alleviate the situation.
		*/
		double PowerEmergencyFraction;

		/*
		**	This specifies the percentage of the base (by building quantity) that should
		**	be composed of airstrips.
		*/
		double AirstripRatio;

		/*
		**	Limit the number of airstrips to this amount.
		*/
		int AirstripLimit;

		/*
		**	This specifies the percentage of the base (by building quantity) that should
		**	be composed of helipads.
		*/
		double HelipadRatio;

		/*
		**	Limit the number of helipads to this amount.
		*/
		int HelipadLimit;

		/*
		**	This specifies the percentage of the base (by building quantity) that should
		**	be composed of Tesla Coils.
		*/
		double TeslaRatio;

		/*
		**	Limit tesla coil production to this maximum.
		*/
		int TeslaLimit;

		/*
		**	This specifies the percentage of the base (by building quantity) that should
		**	be composed of anti-aircraft defense.
		*/
		double AARatio;

		/*
		**	Limit anti-aircraft building quantity to this amount.
		*/
		int AALimit;

		/*
		**	This specifies the percentage of the base (by building quantity) that should
		**	be composed of defensive structures.
		*/
		double DefenseRatio;

		/*
		**	This is the limit to the number of defensive building that can be built.
		*/
		int DefenseLimit;

		/*
		**	This specifies the percentage of the base (by building quantity) that should
		**	be composed of war factories.
		*/
		double WarRatio;

		/*
		**	War factories are limited to this quantity for the computer controlled player.
		*/
		int WarLimit;

		/*
		**	This specifies the percentage of the base (by building quantity) that should
		**	be composed of infantry producing structures.
		*/
		double BarracksRatio;

		/*
		**	No more than this many barracks can be built.
		*/
		int BarracksLimit;

		/*
		**	Refinery building is limited to this many refineries.
		*/
		int RefineryLimit;

		/*
		**	This specifies the percentage of the base (by building quantity) that should
		**	be composed of refineries.
		*/
		double RefineryRatio;

		/*
		**	The computer is limited in the size of the base it can build. It is limited to the
		**	size of the largest human opponent base plus this surplus count.
		*/
		int BaseSizeAdd;

		/*
		**	If the power surplus is less than this amount, then the computer will
		**	build power plants.
		*/
		int PowerSurplus;

		/*
		**	The computer will build infantry if their cash reserve is greater than this amount.
		*/
		int InfantryReserve;

		/*
		**	This factor is multiplied by the number of buildings in the computer's base and infantry
		**	are always built until it matches that number.
		*/
		int InfantryBaseMult;

		/*
		**	Solo play has money crate amount fixed according to this rule value.
		*/
		int SoloCrateMoney;

		/*
		 * A money crate that pays its [Powerups] value adds up to this many credits to it at random.
		 */
		int CrateMoneyBonus;

		/*
		 * These let an armor or firepower crate upgrade an object that a crate of the same
		 * kind already upgraded.
		 */
		bool IsArmorCrateStacking;
		bool IsFirepowerCrateStacking;

		/*
		 * This is the strength given to a terrain object that declares none of its own
		 * -- trees, mostly.
		 */
		int TreeStrength;

		/*
		**	If a unit type is specified here, then the unit crate will generate
		**	a unit of this type (always).
		*/
		UnitTypeClass const * UnitCrateType;

		/*
		**	This is the time to delay between patrol-to-waypoint target scanning.
		*/
		double PatrolTime;

		/*
		**	This is the time interval that checking to create teams will span. The
		**	smaller this number, the more often checking for team creation will occur.
		*/
		TypeList<int> TeamDelays;

		// [General] TeamRetaliate (Ares): yes makes an idle team turn on whoever hurts a member. The default, no, is
		// gamemd's response, which only regroups an annoyed team.
		bool IsTeamRetaliate = false;

		// [General] AIAttackModesFire (ours): yes lets a computer house fire a super weapon whose SW.AITargeting is
		// Attack, LowPower or LowPowerAttack. The default, no, matches the real Mental Omega, where those modes never
		// activated in four long runs although the house was attacked. Human auto-fire is not affected.
		bool IsAIAttackModesFire = false;

		// [General] FirestormTriggerHumans (ours): the Activate and Deactivate Firestorm trigger actions also work on a
		// house a player controls. Ares supports them for computer houses only, which is the default.
		bool IsFirestormTriggerHumans = false;

		// [General] ReadLateTypes (ours): the default, yes, reads the section of every type that a rule key names after its list
		// was read. no is gamemd's single pass: such a type keeps its defaults. Used while the rules load; not saved.
		bool IsReadLateTypes = true;

		// [General] AirstrikeRechargeAnyTarget (ours): the default, yes, makes an airstrike recharge refuse every call. no is gamemd's
		// rule (AirstrikeClass::CanFire, 0x41D7E0): a call on another target than the last strike's skips the recharge.
		bool IsAirstrikeRechargeAnyTarget = true;

		// [GlobalControls] AllowParallelAIQueues (Ares): no lets a computer house build in one factory of a kind at a time.
		bool IsAllowParallelAIQueues = true;

		// [GlobalControls] DebugKeysEnabled (Ares): no turns the Dump Types and Dump AI Base Plan commands into a message.
		bool IsDebugKeysEnabled = true;

		// [GlobalControls] AllowBypassBuildLimit (Ares), one per difficulty in the order of TeamDelays: no keeps a computer
		// house from creating a team that would take a type past its BuildLimit. Unset lets every difficulty do so.
		bool IsBypassBuildLimitSet = false;
		bool AllowBypassBuildLimit[DIFF_COUNT] = {true, true, true};

		/*
		 * This is the delay, expressed in game frames, before a computer house first
		 * picks an enemy to hate, with one entry per difficulty level. It is only ever
		 * imposed outside of solo play, where an enemy is settled upon immediately.
		 */
		TypeList<int> AIHateDelays;

		/*
		 * This is how long a team may wait, expressed in game frames, without ever
		 * receiving a member before it gives up and dissolves itself. Only teams outside
		 * of solo play are abandoned this way, since a scenario may well raise a team
		 * long before the reinforcement that fills it arrives.
		 */
		int DissolveUnfilledTeamDelay;

		/*
		 * These are the scores, one entry per difficulty level, that the computer gives
		 * each kind of enemy object while hunting for the best Ion Cannon target.
		 */
		TypeList<int> AIIonCannonConYardValue;
		TypeList<int> AIIonCannonWarFactoryValue;
		TypeList<int> AIIonCannonPowerValue;
		TypeList<int> AIIonCannonEngineerValue;
		TypeList<int> AIIonCannonThiefValue;
		TypeList<int> AIIonCannonHarvesterValue;
		TypeList<int> AIIonCannonMCVValue;
		TypeList<int> AIIonCannonAPCValue;
		TypeList<int> AIIonCannonBaseDefenseValue;
		TypeList<int> AIIonCannonPlugValue;
		TypeList<int> AIIonCannonHelipadValue;
		TypeList<int> AIIonCannonTempleValue;
		TypeList<int> AIIonCannonTechCenterValue;

		/*
		 * If the computer's spare cash falls below this amount, it switches to its
		 * alternate production priorities instead of its preferred build order.
		 */
		int AIAlternateProductionCreditCutoff;

		// The lists of [AITargetTypes] and [AIScriptsList], which the Phobos trigger events and script lines name by index.
		std::vector<std::vector<std::string>> AITargetTypeLists;
		std::vector<std::vector<std::string>> AIScriptLists;

		/*
		 * This is the percentage of the normal starting credits a computer house is
		 * given in a multiplayer game, with one entry per difficulty level.
		 */
		TypeList<int> MultiplayerAICreditMultipliers;

		/*
		 * These bound the number of base defense teams the computer keeps, one entry
		 * per difficulty level, hardest game setting first. The minimum applies only if
		 * UseMinDefenseRule is true.
		 */
		TypeList<int> MinimumAIDefensiveTeams;
		TypeList<int> MaximumAIDefensiveTeams;

		/*
		 * This is the greatest number of teams the computer will keep in the field,
		 * with one entry per difficulty level, hardest game setting first.
		 */
		TypeList<int> TotalAITeamCap;

		/*
		 * This is the chance that the computer answers a power shortage by adding a
		 * turbine upgrade to a plant it already owns rather than building another.
		 */
		double AIUseTurbineUpgradeChance;

		/*
		 * This is the chance, one entry per difficulty level and hardest game setting
		 * first, that a newly built unit is sent to the oldest team still waiting for
		 * members.
		 */
		TypeList<int> FillEarliestTeamProbability;

		/*
		**	This is the arbitrary delay to make all cloaking objects remain uncloaked
		**	before having it recloak.
		*/
		double CloakDelay;

		/*
		**	This is an overall game apparent speed bias to use for object
		**	movement purposes.
		*/
		double GameSpeedBias;

		/*
		**	If a potential target is close to the base then increase
		**	the likelyhood of attacking it by this bias factor.
		*/
		double NervousBias;

		/*
		**	When an explosive object explodes, the damage will spread out
		**	by this factor. The value represents the number of cells radius
		**	that the damage will spread for every 100 points of raw damage at
		**	the explosion center point.
		*/
		double ExplosionSpread;

		/*
		**	For weapons specially marked to check for nearby friendly buildings
		**	when scanning for good targets, this indicates the scan radius. Such
		**	weapons will supress firing on enemies if they are in close proximity
		**	to allied buildings.
		*/
		LEPTON SupressRadius;

		/*
		**	This is the maximum number of IQ settings available. The human player is
		**	presumed to be at IQ level zero.
		*/
		int MaxIQ;

		/*
		**	The IQ level at which super weapons will be automatically fired by the computer.
		*/
		int IQSuperWeapons;

		/*
		**	The IQ level at which production is automatically controlled by the computer.
		*/
		int IQProduction;

		/*
		**	The IQ level at which newly produced units start out in guard area mode instead
		**	of normal guard mode.
		*/
		int IQGuardArea;

		/*
		**	The IQ level at which the computer will be able to decide what gets repaired
		**	or sold.
		*/
		int IQRepairSell;

		/*
		**	At this IQ level or higher, a unit is allowed to automatically try to crush
		**	an atagonist if possible.
		*/
		int IQCrush;

		/*
		**	The unit/infantry will try to scatter if an incoming threat
		**	is detected.
		*/
		int IQScatter;

		/*
		**	IQ level at which the computer will scan the contents of a transport
		**	in order to pick the best target to fire upon.
		*/
		int IQContentScan;

		/*
		**	Read and saved, but no gate uses it: gamemd.exe compares no IQ level with
		**	this value (RulesClass::Read_IQ stores it only).
		*/
		int IQAircraft;

		/*
		**	Checks for and replaces lost harvesters.
		*/
		int IQHarvester;

		/*
		**	The base IQ (the house's IQ= value from the map, or 0 for a computer house that a
		**	skirmish or multiplayer match sets up) at which a damaged structure may be sold.
		*/
		int IQSellBack;

		/*
		 * This is the number of cells of clearance the computer leaves between the
		 * buildings of its base when it lays out base nodes.
		 */
		int AIBaseSpacing;

		// Placement searches a computer structure may fail before its base node is dropped; 0 never drops it.
		int AIPlacementSearchFailures;

		// How far, in cells, from its construction yard the computer may place a naval yard.
		int AINavalYardAdjacency;

		/*
		**	The silver and wood crates in solo play will have these powerups.
		*/
		CrateType SilverCrate;
		CrateType WoodCrate;
		CrateType WaterCrate;

		/*
		**	This specifies the minimum number of crates to place on the map in spite
		**	of the number of actual human players.
		*/
		int CrateMinimum;

		/*
		**	This specifies the crate maximum quantity to use.
		*/
		int CrateMaximum;

		/*
		**	Landing zone maximum alternate zone scan radius.
		*/
		LEPTON LZScanRadius;

		/*
		 * This is the flare dropped to mark a drop zone. While it burns it reveals the
		 * map around itself, and it vanishes if a building is placed over it.
		 */
		AnimTypeClass const * FlareAnim;

		/*
		**	Multiplayer default settings.
		*/
		int MPMoney;
		int MPMaxMoney;
		int MPUnitCount;
		int MPBuildLevel;

		/*
		**	Drop zone reveal radius.
		*/
		LEPTON DropZoneRadius;

		/*
		**	This is the delay that multiplayer messages will remain on the screen.
		*/
		double MessageDelay;

		// The CSF label printed with the silos needed warning, or empty for no message (Ares Message.SilosNeeded).
		std::string MessageSilosNeeded;

		/*
		**	Savour delay between when scenario detects end and the actual
		**	end of the play.
		*/
		double SavourDelay;

		/*
		**	This is the maximum number of multiplayers allowed.
		*/
		int MaxPlayers;

		/*
		**	This is the delay between 'panic attacks' when the computer's base is under
		**	attack. This delay gives the previously assigned units a chance to affect the
		**	attacker before the computer sends more.
		*/
		double BaseDefenseDelay;

		/*
		**	These values control the team suspension logic for dealing with immedate base threats.
		**	When the base is attacked, all teams with less than the specified priority will be
		**	temporarily put on hold for the number of minutes specified.
		*/
		int SuspendPriority;
		double SuspendDelay;

		// A crewed building's refund is divided by its owner's side divisor to get its survivor count.
		int AlliedSurvivorDivisor;
		int SovietSurvivorDivisor;
		int ThirdSurvivorDivisor;

		/*
		**	This is the aircraft reload rate expressed in minutes per ammo load.
		*/
		double ReloadRate;

		/*
		**	The average time (in minutes) between the computer autocreating a team
		**	from the team's autocreate list.
		*/
		double AutocreateTime;

		/*
		**	Build up time for buildings (minutes).
		*/
		double BuildupTime;

		/*
		 * These control the harvester's docking cycle -- the load rate is the frame
		 * delay of each harvesting step, the dump rate the minutes an unload takes.
		 */
		int HarvesterLoadRate;
		double HarvesterDumpRate;
		// HarvesterScanAfterUnload (Phobos), for harvester types that do not set it.
		bool IsHarvesterScanAfterUnload;
		// DecloakDamagedTargets (Phobos), for warheads that do not set it.
		bool IsDecloakDamagedTargets;

		// DisplayIncome, DisplayIncome.Houses, DisplayIncome.Delay and DisplayIncome.AllowAI of [AudioVisual] (Phobos): the credit text
		// of an income, for building types that do not set their own. Unset, nothing shows. The text shows for a computer player's
		// income only with AllowAI.
		FlyingMoneyKeys DisplayIncome;
		int DisplayIncomeDelay = 15;
		bool IsDisplayIncomeAllowAI = true;

		// DrainMoneyDisplay, .Houses, .OnTarget and .OnTarget.UseDisplayIncome of [AudioVisual] (Phobos): the credit text of a drain,
		// for techno types that do not set their own.
		FlyingMoneyKeys DrainMoneyDisplay;
		bool IsDrainMoneyDisplayOnTarget = false;
		bool IsDrainMoneyDisplayOnTargetUseDisplayIncome = true;

		// The CombatAlert keys of [AudioVisual] (Phobos): a radar event and a voice or EVA line when the local player's non-structure
		// objects take damage. CombatAlertDefault is 1 or 0 when set and -1 for "every object except an insignificant or spawned one".
		// AmphibiousUnload and NoQueueUpToUnload (Phobos), for vehicle types that do not set them: a transport unloads its passengers
		// onto the cells their own speed type can cross, and unloads all of them in one frame.
		bool IsAmphibiousUnload;
		bool IsNoQueueUpToUnload;

		// NoQueueUpToEnter, NoQueueUpToEnter.BoardDistance (leptons) and AmphibiousEnter (Phobos), for types that do not set them: a passenger
		// boards a vehicle transport once it is within the board distance, and boards one that stands on water.
		// ExtendedAircraftMissions and ExtendedAircraftMissions.UnlandDamage (Phobos), for aircraft types that do not set them.
		bool IsExtendedAircraftMissions;
		int ExtendedAircraftMissionsUnlandDamage;

		bool IsNoQueueUpToEnter;
		int NoQueueUpToEnterBoardDistance;
		bool IsAmphibiousEnter;

		// AttackMove.Aggressive, AttackMove.UpdateTarget and the two attack-move targeting delays (Phobos), for types that do not
		// set them; a delay of -1 is unset. AttackMove.IgnoreWeaponCheck lets an unarmed object take an attack-move order.
		bool IsAttackMoveAggressive;
		bool IsAttackMoveUpdateTarget;
		bool IsAttackMoveIgnoreWeaponCheck;

		// ApproachTarget.StopWhenInRange (Phobos), for types that do not set it.
		bool IsApproachTargetStopWhenInRange;
		int AIAttackMoveTargetingDelay;
		int PlayerAttackMoveTargetingDelay;

		bool IsCombatAlert;
		int CombatAlertDefault;
		bool IsCombatAlertIgnoreBuilding;
		bool IsCombatAlertSuppressIfInScreen;
		int CombatAlertInterval;
		bool IsCombatAlertSuppressIfAllyDamage;
		bool IsCombatAlertMakeAVoice;
		bool IsCombatAlertUseFeedbackVoice;
		bool IsCombatAlertUseAttackVoice;
		bool IsCombatAlertUseEVA;
		// [Basic] RepairBaseNodes (Phobos): computer houses of a campaign mission repair the structures they build or receive.
		bool IsRepairBaseNodes;
		// Promote.IncludeSpawns (Phobos), for types that do not set it.
		bool IsPromoteIncludeSpawns;
		// OpenTopped.IgnoreRangefinding (Phobos), for transport types that do not set it.
		bool IsOpenToppedIgnoreRangefinding;
		// OpenTopped.UseTransportRangeModifiers and OpenTopped.CheckTransportDisableWeapons (Phobos), for transport types that
		// do not set them.
		bool IsOpenToppedUseTransportRangeModifiers;
		bool IsOpenToppedCheckTransportDisableWeapons;
		// MindControl.IgnoreSize, MindControlLink.VisibleToHouse and MultiMindControl.ReleaseVictim (Phobos), for
		// controller types that do not set them.
		bool IsMindControlIgnoreSize;
		unsigned MindControlLinkVisibleToHouse;
		bool IsMultiMindControlReleaseVictim;
		// ShieldApplyArmorMult (Phobos): a shield's damage is divided by its object's armor multipliers, for a shield type that does not set ApplyArmorMult.
		bool IsShieldApplyArmorMult;
		// ProjectileInterceptable, Interceptor.GuardRange.IsCylindrical and Interceptor.ApplyFirepowerMult (Phobos): the
		// values for projectiles and interceptors that do not set them.
		bool IsProjectileInterceptable;
		bool IsInterceptorGuardRangeCylindrical;
		bool IsInterceptorApplyFirepowerMult;
		// The Crit.* [CombatDamage] keys (Phobos): the values for warheads that do not set them.
		bool IsCritApplyChancePerTarget;
		bool IsCritExtraDamageApplyFirepowerMult;
		// Splits.TargetingDistance.Cylindrical, Splits.AllowRepeatTargets, Splits.UseWeaponTargeting, Airburst.UseCluster,
		// Airburst.TargetAsSource.SkipHeight and AirburstWeapon.ApplyFirepowerMult (Phobos): the values for projectiles
		// that do not set them.
		bool IsSplitsTargetingDistanceCylindrical;
		bool IsSplitsAllowRepeatTargets;
		bool IsSplitsUseWeaponTargeting;
		bool IsAirburstUseCluster;
		bool IsAirburstTargetAsSourceSkipHeight;
		bool IsAirburstWeaponApplyFirepowerMult;
		ProjectileDefaults ProjectileDefault;
		WeaponDefaults WeaponDefault;
		bool IsCritAnimOnAffectedTargets;
		bool IsCritSuppressWhenIntercepted;
		// BuildingTypeSelectable (Phobos): the type-select key selects structures too, not only those that undeploy.
		bool IsBuildingTypeSelectable;
		// AttachEffect.ReplaceLongerDuration (Phobos): the value for warheads that do not set it.
		bool IsAttachEffectReplaceLongerDuration;
		// DiscardOn.Sequences.Immediate, DiscardOn.MoveBasedOnDestination and DiscardOn.ConsiderHarvestingAsStationary
		// (Phobos): the values for attached effect types that do not set them.
		bool IsDiscardOnSequencesImmediate;
		bool IsDiscardOnMoveBasedOnDestination;
		bool IsDiscardOnConsiderHarvestingAsStationary;
		// AttachEffects.AttachOnOwnerChange (Phobos): the value for countries that do not set AttachEffect.AttachOnOwnerChange.
		bool IsAttachEffectsAttachOnOwnerChange;
		// ForceWeapon.InRange.TechnoOnly, ForceWeapon.InRange.ApplyRangeModifiers and
		// ForceAAWeapon.InRange.ApplyRangeModifiers (Phobos): the values for techno types that do not set them.
		bool IsForceWeaponInRangeTechnoOnly;
		bool IsForceWeaponInRangeApplyRangeModifiers;
		bool IsForceAAWeaponInRangeApplyRangeModifiers;
		// BuildingProductionQueue (Phobos): structures queue behind the one under construction as units do.
		bool IsBuildingProductionQueue;
		// Explodes.KillPassengers (Phobos): whether an exploding object kills its passengers, for types that do not say.
		bool IsExplodesKillPassengers;

		/*
		**	This is the amount of damage done by the atom bomb in solo missions. The
		**	damage done during multiplay will be 1/5th this value.
		*/
		int AtomDamage;

		/*
		**	This array controls the difficulty affects on the game. There is one
		**	difficulty class object for each difficulty level.
		*/
		DifficultyClass Diff[DIFF_COUNT];

		/*
		 * The time quake will do this percentage of damage to all units and buildings
		 * in the game. The number is expressed as a floating point percentage.
		 */
		double QuakeDamagePercent;

		/*
		**	Percentage chance that a time quake will occur with each chronoshift use.
		*/
		double QuakeChance;

		/*
		**	Ore (Tiberium) growth rate. The value is the number of minutes between
		**	growth steps.
		*/
		double GrowthRate;

		/*
		**	This specifies the number of minutes between each shroud regrowth process.
		*/
		double ShroudRate;

		/*
		 * This specifies the number of minutes between each fog of war regrowth pass.
		 */
		double FogRate;

		/*
		 * This specifies the number of minutes between each ice growth pass. Only snow
		 * theaters grow ice.
		 */
		double IceGrowthRate;

		/// Unused
		double VeinGrowthRate;

		/*
		 * This is how long cracked ice takes to heal back to solid, in game frames.
		 */
		int IceSolidifyDelay;

		/*
		 * These control how the ambient light drifts toward its desired level -- the
		 * rate is the delay in minutes between steps, the step how far each one moves.
		 */
		double AmbientLightChangeRate;
		double AmbientLightChangeStep;

		/*
		**	This is the average minutes between each generation of a random crate
		**	to be placed on the map if generating of random crates is indicated.
		*/
		double CrateTime;

		/*
		**	This specifies the number of minutes remaining before that if the mission timer
		**	gets to this level or below, it will be displayed in red.
		*/
		double TimerWarning;

		// The percent chance an object killed by Ares tiberium damage comes back as a SmallVisceroid.
		int TiberiumTransmogrify;

		// Does a queued cell that can no longer spread leave the spread queue? In gamemd it stays and uses up spreads (0x722440).
		bool IsTiberiumSpreadFix;

		// TiberiumDamageEnabled (Ares): objects that are not tiberium-proof are hurt on entering a tiberium cell.
		bool IsTiberiumDamageEnabled;

		// TiberiumHealEnabled (Ares): objects that heal on tiberium mend while they stand on it.
		bool IsTiberiumHealEnabled;

		/*
		**	This specifies the minutes of delay between recharges for these
		**	special weapon types.
		*/
		double NukeTime;
		double EMPulseTime;
		double IonCannonTime;
		double FirestormTime;

		/*
		**	Other miscellaneous delay times.
		*/
		double SpeakDelay;
		double DamageDelay;

		// StealthSpeakDelay (Ares): the minutes before the cloaked unit detected line may play again.
		double StealthSpeakDelay;

		// SubterraneanSpeakDelay (Ares): the minutes before the subterranean unit detected line may play again.
		double SubterraneanSpeakDelay;

		/*
		 * Degrade.* (Ares): with IsDegradeEnabled, a house short of power loses DegradeAmountConsumer hitpoints on each structure
		 * that needs power, and DegradeAmountNormal on each other one, every DamageDelay minutes, while the structure is above
		 * DegradePercentage of its strength (below 0 for ConditionYellow).
		 */
		bool IsDegradeEnabled;
		double DegradePercentage;
		int DegradeAmountNormal;
		int DegradeAmountConsumer;

		/*
		**	This is the gravity constant used to control the arcing and descent of ballistic
		**	object such as grenades and artillery.
		*/
		int Gravity;

		/*
		 * This is the height, expressed in leptons, that an object must gain before its
		 * sight range widens by another increment.
		 */
		LEPTON LeptonsPerSightIncrease;

		/*
		**	The speed at which a projectile that travels at or slower will cause
		**	objects in the target location to scatter. This simulates the ability
		**	of targets to run for cover if the projectile gives them enough time
		**	to react.
		*/
		MPHType Incoming;

		/*
		**	Minimum and maximum damage allowed per shot.
		*/
		int MinDamage;
		int MaxDamage;

		/*
		 * This is the rate of repair for units and buildings. The rate is the
		 * number of strength points repaired per repair clock tick. The cost of
		 * repair is the (floating point) fractional cost to repair the object based
		 * on the full price of the object. Example; a value of 50% means that to
		 * repair the object from 1 damage point to full strength would cost 50% of
		 * the cost to build it from scratch.
		 */
		int RepairStep;
		double RepairPercent;
		int IRepairStep;
		// URepairStep (Ares): the vehicle heal step on tiberium, below 0 for RepairStep.
		int URepairStep;

		// Credits a campaign house with PlayerControl=yes gains (or loses) on Easy and on Hard, at the scenario's start.
		int CampaignMoneyDeltaEasy;
		int CampaignMoneyDeltaHard;

		/*
		**	This is the rate that objects with self healing will heal. They will repair a bit
		**	every 'this' number of minutes.
		*/
		double RepairRate;
		double URepairRate;
		double IRepairRate;

		/*
		 * Self healing reads these rather than RepairRate and ConditionYellow; a rate or
		 * cap below zero falls back to the setting it replaces, and a step below one is
		 * raised to one, so nothing here switches healing off.
		 */
		int SelfHealStep;
		double SelfHealRate;
		double SelfHealCap;

		/*
		 * These floating point values are used to determine the status (health bar
		 * color) of the game objects. Objects in the 'yellow' are in a cautionary
		 * state. Object in the 'red' are in a danger state.
		 */
		double ConditionGreen;
		double ConditionYellow;
		double ConditionRed;

		/*
		**	Average number of minutes between infantry random idle animations.
		*/
		double RandomAnimateTime;

		/*
		**	Close enough distance that is used to determine if the object should
		**	stop movement when blocked. If the distance to the desired destination
		**	is equal to this distance or less, but the path is blocked, then consider
		**	the object to have gotten "close enough" to the destination to stop.
		*/
		LEPTON CloseEnoughDistance;

		/*
		**	Stray distance to group team members within. The larger the distance,
		**	the looser the teams will move.
		*/
		LEPTON StrayDistance;

		/*
		**	The stray distance a team uses while it gathers (script lines 53 and 54),
		**	which lets bigger teams gather without regrouping.
		*/
		LEPTON RelaxedStrayDistance;

		// Distance an Area Guard unit may drift from a guarded foot object before it returns.
		LEPTON GuardModeStrayDistance;

		/*
		**	If a vehicle is closer than this range to a target that it can crush
		**	by driving over it, then it will try to drive over it instead of firing
		**	upon it. The larger the value, the greater the 'bigfoot crush syndrome' is
		**	has.
		*/
		LEPTON CrushDistance;

		/*
		**	For area effect crate bonus items will affect all objects within this radius.
		*/
		LEPTON CrateRadius;

		/*
		**	Maximum scatter distances for homing and non-homing projectiles.
		*/
		LEPTON HomingScatter;
		LEPTON BallisticScatter;

		/*
		**	This is the refund percentage when selling off buildings and units
		**	on the repair pad (service depot).
		*/
		double RefundPercent;

		/*
		**	The strength of bridges is held here. By corollary, the strength of the
		**	demolition charge carried by Tanya is equal to this value as well.
		*/
		int BridgeStrength;

		/*
		**	This is the overall build speed bias. Multiply this value by the normal build
		**	delay to get the effective build delay.
		*/
		double BuildSpeedBias;

		/*
		**	This is the delay between the time a C4 bomb is planted and the time it will
		**	explode. The longer the delay, the greater safety margin for a demolitioner
		**	type. The short the delay, the less time the victim has to sell the building
		**	off.
		*/
		double C4Delay;

		/*
		**	The computer will only repair a structure if it has spare money greater than this
		**	amount. The thinking is that this will prevent the computer from frittering away
		**	all it's cash on repairing and thus leaving nothing for production of defenses.
		*/
		int RepairThreshhold;

		/*
		**	This is the delay (in minutes) between retries of a failed path. The longer the
		**	delay the faster the system, but the longer the units take to react to a blocked
		**	terrain event.
		*/
		double PathDelay;

		/*
		 * This is how long a unit waits, expressed in game frames, before it gives up
		 * on a blocked path and tries to route around the obstruction.
		 */
		int BlockagePathDelay;

		/*
		**	This is the special (debug version only) movie recorder timeout value. Each second
		**	results in about 2-3 megabytes.
		*/
		double MovieTime;

		/*
		**	These are the Tiberium scan distances. The short range scan is used to determine if the
		**	current field has been exhausted. The long range scan is used when finding a Tiberium
		**	field to harvest. Keep these ranges as small as possible.
		*/
		LEPTON TiberiumShortScan;
		LEPTON TiberiumLongScan;

		/*
		**	How many cells away a harvester may be from a free refinery and still reserve it. Farther
		**	than this it drives to the nearest refinery of any kind and waits there. A Chrono Miner
		**	uses ChronoHarvTooFarDistance.
		*/
		int HarvesterTooFarDistance;
		int ChronoHarvTooFarDistance;

		/*
		 * The chrono warp of a teleporting object. Unless ChronoTrigger is off, the object waits
		 * its distance in leptons divided by ChronoDistanceFactor before it jumps, never less than
		 * ChronoMinimumDelay, and less than ChronoRangeMinimum leptons away it waits ChronoMinimumDelay.
		 * After the jump it holds ChronoDelay frames where it landed. ChronoReinfDelay is the hold
		 * a chrono reinforcement (trigger action 107) is given when it is placed; its landing then
		 * sets the hold to ChronoDelay (gamemd 0x719983), so the two only differ before that.
		 */
		int ChronoDelay;
		int ChronoReinfDelay;
		bool ChronoTrigger;
		int ChronoDistanceFactor;
		int ChronoMinimumDelay;
		int ChronoRangeMinimum;

		/*
		 * Whether a super weapon that a structure grants stays usable and keeps charging while a
		 * Chrono Legionnaire erases that structure. When it is false the weapon is suspended, as it
		 * is while its structure is unpowered, and it resumes once the erase stops.
		 */
		bool ChronoErasedSuperWeapons;

		/*
		 * Whether a structure that packs up into a vehicle first moves allied soldiers off the cell
		 * the vehicle appears on and waits a few seconds for it to clear. When it is false a soldier
		 * on that cell makes the vehicle fail to appear, and the sale is refunded.
		 */
		bool UndeployScattersInfantry;

		/*
		 * Whether trigger event 82 holds while the trigger's house owns no more than the count it names.
		 * When it is false the event holds only while the house owns fewer than that count.
		 */
		bool IsHouseDoesNotOwnAtMost;

		/*
		 * This is how often an ion storm throws a lightning bolt, expressed as a chance
		 * in 1000 per game frame.
		 */
		int LightningFrequency;

		/*
		 * This is the percentage chance that a lightning bolt strikes a random cell
		 * instead of hunting for a lightning rod or some other worthwhile target.
		 */
		int LightningRandomness;

		/*
		 * This is the damage a lightning bolt inflicts where it strikes.
		 */
		int LightningDamage;

		/// Unused
		int LightningDuration;

		/*
		 * This is the warning period between an ion storm being triggered and the storm
		 * actually breaking, expressed in seconds.
		 */
		int LightningDeferment;

		/*
		 * This is the percentage chance that a destroyable cliff tile collapses when
		 * something damages the cell it occupies.
		 */
		int CollapseChance;

		/*
		 * This is the total amount of weed a house can store, and the divisor the weed
		 * gauge on the sidebar is drawn against. A house must fill this store before its
		 * chemical missile will recharge, so it doubles as the price of that weapon.
		 */
		int WeedCapacity;

		/*
		 * These brighten a unit, an infantryman or an aircraft beyond the light of the
		 * cell it stands in, so that objects read clearly against the terrain.
		 */
		int ExtraUnitLight;
		int ExtraInfantryLight;
		int ExtraAircraftLight;

		/*
		**	Is the computer paranoid? If so, then it will band together with other computer
		**	paranoid players when the situation looks rough.
		*/
		bool IsComputerParanoid;

		// Whether computer houses may ally with one another (gamemd's RulesClass::AlliesAllowed,
		// read from [MultiplayerDialogSettings]). Not serialized; the rules INI sets it on every start.
		bool AlliesAllowed;

		// Whether a player may make or break an alliance during a match ([MultiplayerDialogSettings]).
		bool AllyChangeAllowed;

		/*
		**	Should helicopters shuffle their position between firing on their
		**	target?
		*/
		bool IsCurleyShuffle;

		/*
		 * If true, then a construction yard produces for every country of a type's Owner list
		 * rather than for the country it was built by, which is what a rules set with one MCV
		 * per faction needs once an MCV comes out of a captured factory.
		 */
		bool IsMultiMCV;

		/*
		 * If true, the sidebar sweep applies every gate of what a house may build, so a cameo whose
		 * prerequisites, tech level or ownership fail is removed and its production cancelled.
		 * gamemd's strip sweep (0x6AA600) always does this. If false, the sweep checks only the
		 * build limit and keeps such cameos.
		 */
		bool IsRecheckPrerequisites;

		/*
		 * If true, each sidebar strip holds 225 cameos. Otherwise it holds 75, the capacity of the
		 * array gamemd keeps per tab; a strip refuses a cameo once it is full.
		 */
		bool IsLargeSidebarStrips;

		/*
		 * If true, sidebar strips are ordered by CameoSortOrder, group and declaration order.
		 * Otherwise they keep Yuri's Revenge's order.
		 */
		bool IsUseCameoSortOrder;

		// SortCameoByName (Phobos): Yuri's Revenge's order compares type IDs before the names shown.
		bool IsSortCameoByName;

		/*
		 * If true, an ammunition-limited armed aircraft may take planned orders in planning mode, and
		 * goes to a dock to rearm when its ammunition runs out, then carries on with the order it left.
		 * If false, planning mode refuses every aircraft, as gamemd's AircraftTypeClass::CanUseWaypoint
		 * (0x41CB50) does, except one with ExtendedAircraftMissions (Phobos), which may always take planned orders.
		 */
		bool AircraftWaypointReload;

		/*
		 * If true, a path search that the hierarchical zone corridor could not solve in its five tries
		 * runs once more with no corridor before it gives up. gamemd's AStarClass::Find_Path (0x42C900)
		 * gives up there, which leaves a unit whose corridor crosses a blocked diagonal link stuck.
		 * Not in gamemd; off by default.
		 */
		bool PathUnrestrictedFallback;

		/*
		 * If true, a click that attacks a building or unit standing on a waypoint starts that path at its first
		 * waypoint, so the legs before the attack run first. If false, the path starts at the clicked waypoint,
		 * and the attack starts at once.
		 */
		// Read only when the local player clicks, so it is neither saved nor part of the checksum.
		bool WaypointAttackFromFirst;

		/*
		 * If the fog is to be blended evenly into the terrain beneath it, then this flag
		 * will be true. Otherwise the fog is dithered on, covering every other pixel in a
		 * checkerboard so that half the terrain still shows through.
		 */
		bool IsBlendedFog;

		/*
		**	If the computer players will go to easy mode if there is more
		**	than one human player, this flag will be true.
		*/
		bool IsCompEasyBonus;

		/*
		**	If fine control of difficulty settings is desired, then set this value to true.
		**	Fine control allows 5 settings. The coarse control only allows three settings.
		*/
		bool IsFineDifficulty;

		/*
		**	If the harvester is to explode more violently than normal
		**	if it is carrying cargo, then this flag will be true.
		*/
		bool IsExplosiveHarvester;

		// TiberiumExplosiveWarhead (Ares): under Ares rules the warhead of that blast, with its own CellSpread; NULL deals no damage.
		WarheadTypeClass const * TiberiumExplosiveWarhead;
		// TiberiumExplosiveAnim (Ares): under Ares rules the animation of that blast, shown even when it deals no damage.
		AnimTypeClass const * TiberiumExplosiveAnim;

		/*
		**	Show the health bar on the enemy units?
		*/
		bool IsHealthBar;

		/*
		**	If the base is to be revealed to a new ally, then this
		**	flag will be true.
		*/
		bool IsAllyReveal;

		/*
		**	Can the helipad (and airfield) be purchased separately from the associated
		**	aircraft.
		*/
		bool IsSeparate;

		/*
		**	Give target cursor for trees? Doing this will make targetting of trees easier.
		*/
		bool IsTreeTarget;

		/*
		**	Should civilan buildings and civilians display their true name rather than
		**	the generic "Civilian Building" and "Civilain"?
		*/
		bool IsNamed;

		/*
		**	Should player controlled vehicles automatically try to crush nearby infantry
		**	instead of required the player to manually direct them to crush.
		*/
		bool IsAutoCrush;

		/*
		**	Should the player controlled buildings and units automatically return fire when
		**	fired upon?
		*/
		bool IsSmartDefense;

		/*
		**	Should player controlled units try to scatter more easily in order to
		**	avoid damage or threats?
		*/
		bool IsScatter;

		/*
		 * If an object's height above the ground is allowed to widen the area it
		 * reveals, then this flag will be true.
		 */
		bool IsRevealByHeight;

		/*
		 * If subterranean units may be ordered to travel into shrouded territory, then
		 * this flag will be true. Aircraft are barred from it either way.
		 */
		bool IsShroudedSubteranneanMovesAllowed;

		/*
		 * If the shroud is allowed to creep back over ground the player has already
		 * explored, then this flag will be true. The interval is the ShroudRate.
		 */
		bool IsShroudGrow;

		/*
		**	Multiplayer default settings.
		*/
		bool IsMPShadowGrow;
		bool IsMPBasesOn;
		bool IsMPTiberiumGrow;
		bool IsMPCrates;
		bool IsMPAIPlayers;
		bool IsMPCaptureTheFlag;
		bool IsMPBridgeDestruction;
		bool IsMPShortGame;
		bool IsMPBuildOffAlly;
		bool IsMPFogOfWar;
		bool IsMPMCVRedeploys;
		bool IsMPMultiEngineer;
		bool IsMPSuperWeapons;
		int MPGameSpeed;
		ComputerAIType MPComputerAI;

		// The attack plans of the advanced computer player, and how many orders a second each of them may give its army.
		std::vector<AttackPlanType> AttackPlans;
		int AdvancedAIOrders;


		/*
		 * If the computer is allowed to wall in its base, then these flags will be
		 * true. A Nod house needs both; any other side needs only the general one.
		 */
		bool NodAIBuildsWalls;
		bool AIBuildsWalls;

		/*
		 * If the computer must field at least MinimumAIDefensiveTeams defensive teams
		 * before it will consider any other kind of team, then this flag will be true.
		 */
		bool UseMinDefenseRule;

		/*
		 * This is the animation played over an object that an EM pulse has knocked out.
		 */
		AnimTypeClass const * EMPulseSparkles;

		/*
		 * This is the animation whose artwork stands in for an infantryman while he
		 * struggles inside a spider web.
		 */
		AnimTypeClass const * WebbedInfantry;

		/*
		 * This is the radius, in cells, within which a passing jumpjet shimmers any
		 * cloaked object below it, giving the position away.
		 */
		int JumpjetCloakDetectionRadius;

		/*
		 * These bound the number of infantry that arrive in a drop pod delivery. The
		 * count is picked at random between them each time the pods are called in.
		 */
		int DropPodInfantryMinimum;
		int DropPodInfantryMaximum;

		// DropPodTypes (Ares): the infantry names the drop pod superweapon picks from when it has no DropPod.Types, as written.
		std::string DropPodTypes;

		/*
		 * This is how long a unit's talk bubble stays on screen, in game frames.
		 */
		unsigned int TalkBubbleTime;

		/*
		 * These list the buildings that satisfy the GDI and the Nod factory
		 * prerequisite, so a side can meet it with whichever structure it owns.
		 */
		TypeList<int> PrerequisiteGDIFactory;
		TypeList<int> PrerequisiteNodFactory;

		/*
		 * This is the health ratio at or below which an engineer captures a building
		 * rather than merely damaging it (BuildingClass::Engineer_Rule).
		 */
		float EngineerCaptureLevel;

		// The part of its full strength a building above EngineerCaptureLevel loses to an engineer.
		float EngineerDamage;

		// EngineerAlwaysCaptureTech (Ares): an engineer captures a tech structure whatever its health.
		bool IsEngineerAlwaysCaptureTech;

		// RepairStopOnInsufficientFunds (Ares): with false, a human player's structure out of money keeps repair on and resumes once paid.
		bool IsRepairStopOnInsufficientFunds;

		// TogglePowerAllowed (Ares): whether the player can enter power mode and sees the power button. No by default, as
		// Yuri's Revenge has no power mode.
		bool IsTogglePowerAllowed;

		// UnitsUnsellable (Ares): whether vehicles and aircraft that set no Unsellable cannot be sold at UnitSell docks.
		bool IsUnitsUnsellable;

		// DamageAirConsiderBridges (Ares): a blast over a bridge measures its height above the bridge for DamageAirThreshold.
		bool IsDamageAirConsiderBridges;

		// TypeSelectUseDeploy (Ares): under Ares rules, type select also takes the DeploysInto and UndeploysInto types.
		bool IsTypeSelectUseDeploy;

		// EnemyWrench (Ares): whether houses not allied with a structure's owner see its repair wrench.
		bool IsEnemyWrench;

		// The superweapon and structure keys that Phobos adds to the rules' own sections.
		PhobosGlobalKeys PhobosKeys;
		TerrainGlobalKeys TerrainKeys;
		ObjectDisplayDefaults ObjectDisplay;
		DrawGeneralKeys DrawGeneral;
		DrawVisualKeys DrawVisuals;
		RulesInterfaceKeys InterfaceKeys;

		// The values of the Phobos keys for objects that apply to the types without their own (phobostechno.h).
		Boxed<PhobosTechnoGlobals> TechnoKeys;
		// The [RadiationTypes] a weapon's RadType names, and the keys Phobos adds to [Radiation].
		RadiationTypes RadiationKinds;

		// The keys in the rules' own sections that Phobos warheads without their own value follow.
		WarheadDefaults WarheadDefault;

		// The same for the keys of animations.
		AnimDefaults AnimDefault;
		UnitDefaults UnitDefault;
		PhobosGeneralKeys PhobosGeneral;
};


// The multiplayer defaults of the rules files alone, for the lobbies. Rule holds those of the map played last.
RulesClass const & Lobby_Rules(void);
// Has Lobby_Rules read the files anew, after they were loaded again.
void Forget_Lobby_Rules(void);

// Reads a number the original keeps in single precision: cut off as in Yuri's Revenge, or the nearest one with Ares rules.
float Read_Rules_Single(CCINIClass const & ini, char const * section, char const * entry, float defvalue);
