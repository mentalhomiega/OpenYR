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
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

/* $Header: /CounterStrike/WARHEAD.CPP 1     3/03/97 10:26a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : WARHEAD.CPP                                                  *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : 05/20/96                                                     *
 *                                                                                             *
 *                  Last Update : July 19, 1996 [JLB]                                          *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   WarheadTypeClass::As_Pointer -- Convert a warhead type number into a pointer.             *
 *   WarheadTypeClass::Read_INI -- Fetches the warhead data from the INI database.             *
 *   WarheadTypeClass::WarheadTypeClass -- Default constructor for warhead objects.            *
 *   WarheadTypeClass::operator delete -- Returns warhead object back to special memory pool.  *
 *   WarheadTypeClass::operator new -- Allocate a warhead object from the special heap.        *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "armortypes.h"
#include <algorithm>
#include <climits>
#include <cstdio>
#include <cstring>
#include <string_view>
#include <vector>
#include "warhead.h"
#include "ionblast.h"

#include "_rules.h"
#include "_warhead.h"
#include "animtype.h"
#include "ccini.h"
#include "findmake.h"
#include "globals.h"
#include "numparse.h"
#include "partsys.h"
#include "phobosrules.h"
#include "phobostarget.h"
#include "psystype.h"
#include "rules.h"
#include "savestream.h"
#include "shieldtype.h"
#include "house.h"
#include "stimer.h"
#include "techno.h"
#include "super.h"
#include "strutil.h"
#include "suprtype.h"
#include "sun.h"
#include "swizzle.h"
#include "techtype.h"
#include "tracker.h"
#include "vanimtype.h"
#include "vector.h"
#include "warheadrules.h"
#include "weapon.h"


/// <summary>
/// Converts a percentage string into a fractional multiplier.
/// This routine is used when reading the warhead's armor modifier list, where each value
/// may be written either as a percentage or as a plain fraction.
/// </summary>
/// <param name="string">The text to convert.</param>
/// <returns>Returns with the value as a fraction, such that "100%" becomes one.</returns>
float _Parse_Percentage(const char * string)
{
	if (strchr(string, '%')) {
		return((double)atoi(string) / 100);
	}

	return(Parse_Nearest_Double(string, nullptr));
}


void WarheadDefaults::Read(CCINIClass const & ini)
{
	KeyTable::Read(Combat, ini, "CombatDamage");
	KeyTable::Read(General, ini, "General");
	KeyTable::Read(Visual, ini, "AudioVisual");
}


/***********************************************************************************************
 * WarheadTypeClass::WarheadTypeClass -- Default constructor for warhead objects.              *
 *                                                                                             *
 *    This default constructor for a warhead object will fill in all the default values        *
 *    for a warhead. It is presumed that these values will be normal unless specifically       *
 *    overridden by the INI database.                                                          *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/19/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
WarheadTypeClass::WarheadTypeClass(char const * ininame) :
	BASECLASS(ininame),
	Deform(0),
	ProneDamage(1.),
	DeployedDamage(1.),
	DeformThreshhold(0),
	ExplosionSet(),
	SpreadFactor(1),
	InfantryDeath(0),
	WebDuration(20 * TICKS_PER_SECOND),
	WebDurationVariation(25),
	WebRadius(2),
	LimpetFactor(0),
	Particle(NULL),
	IsWallDestroyer(false),
	IsWebby(false),
	CellSpread(0.0f),
	PercentAtMax(1.0f),
	IsWallAbsoluteDestroyer(false),
	BridgeAbsoluteDestroyer(-1),
	IsNukeMaker(false),
	IsMindControl(false),
	IsTemporal(false),
	IsRadiation(false),
	IsParasite(false),
	IsCulling(false),
	CullingBelowHealth{0, 0, -1},
	CullingChance{100, 100, 100},
	IsIvanBomb(false),
	IsAffectsAllies(true),
	IsAffectsEnemies(true),
	IsPsychedelic(false),
	IsPsychicDamage(false),
	IsBullets(false),
	IsElectricAssault(false),
	IsAirstrike(false),
	IsLocomotor(false),
	IsPenetratesBunker(false),
	Locomotor(ClassID_TeleportLocomotion),
	IsPoison(false),
	ShakeXlo(0),
	ShakeXhi(0),
	ShakeYlo(0),
	ShakeYhi(0),
	IsBombDisarm(false),
	Paralyzes(0),
	IsCausesDelayKill(false),
	DelayKillFrames(0),
	DelayKillAtMax(1.0f),
	CombatLightSize(0.0f),
	IsMalicious(true),
	IonRipple(0),
	HasIonRipple(false),
	IsIonCannon(false),
	HasIonCannonDamage(false),
	IonCannonDamage(0),
	HasIonCannonWarhead(false),
	IonCannonWarhead(NULL),
	HasIonCannonBlast(false),
	IonCannonBlast(NULL),
	HasIonCannonBeam(false),
	IonCannonBeam(NULL),
	IsIonCannonRock(true),
	NukeFlashDuration(-1),
	IsMakesDisguise(false),
	IsWoodDestroyer(false),
	IsTiberiumDestroyer(false),
	IsOrganic(false),
	IsSparky(false),
	IsSonic(false),
	IsFire(false),
	IsConventional(false),
	IsRocker(false),
	IsDirectRocker(false),
	IsBright(false),
	IsCLDisableRed(false),
	IsCLDisableGreen(false),
	IsCLDisableBlue(false),
	IsEMEffect(false),
	IsVeinhole(false),
	IsKillDriver(false),
	KillDriverOwner(KILLDRIVER_OWNER_SPECIAL),
	KillDriverBelowPercent(1.0),
	KillDriverChance(1.0),
	IsKillDriverRemoveVeterancy(false),
	IsEffectsRequireDamage(false),
	IsEffectsRequireVerses(true),
	EMPDuration(0),
	EMPCap(-1),
	EMPSparkles(NULL),
	IronCurtainDuration(0),
	IronCurtainCap(-1),
	IronCurtainFlash(-1),
	DisableWeaponsDuration(0),
	CellSpreadMaxAffect(-1),
	TemporalHealthFactor(0.0),
	FlashDuration(0),
	IsAllowZeroDamage(false),
	IsRelativeDamage(false),
	RelativeDamageBuildings(0),
	RelativeDamageAircraft(0),
	RelativeDamageInfantry(0),
	RelativeDamageVehicles(0),
	RelativeDamageTerrain(0),
	IsUnitLostSuppress(false),
	IsRemoveDisguise(false),
	CombatAlertSuppress(-1),
	IsRemoveMindControl(false),
	RemoveMindControlSilent(-1),
	DecloakDamagedTargets(-1),
	IsLaunchSWRealLaunch(true),
	IsLaunchSWIgnoreInhibitors(false),
	IsLaunchSWIgnoreDesignators(true),
	TransactMoney(0),
	IsTransactMoneyDisplayAtFirer(false),
	IsShieldPenetrate(false),
	IsShieldBreak(false),
	IsShieldSkipHitAnim(false),
	IsShieldHitFlash(true),
	ShieldBreakWeapon(nullptr),
	ShieldReceivedDamageMinMultiplier(1.0),
	ShieldReceivedDamageMaxMultiplier(1.0),
	IsDieSoundOverridden(false),
	DieSoundOverride(VOC_NONE),
	IsVoiceDieOverridden(false),
	VoiceDieOverride(VOC_NONE),
	IsAffectsOwner(true),
	IsAffectsOwnerSet(false),
	IsDeathWeaponSuppressVehicles(false),
	IsDeathWeaponSuppressInfantry(false),
	IsMindControlPermanent(false),
	DamageAirThreshold(0),
	SonarDuration(0),
	PreventScatter(-1),
	InfDeathAnim(NULL),
	PreImpactAnim(NULL),
	IsPreImpactAnimMoves(false),
	MaxDebris(0),
	MinDebris(0)
{
	Create_ID();

	Warheads.Add(this);
	AbstractTypePtrTracker.Add(this);

	Size_Armor_Tables();
}


/// <summary>
/// Destructor for warhead objects.
/// This routine will break every link to this warhead before dropping it from the list of
/// warheads the game knows about.
/// </summary>
WarheadTypeClass::~WarheadTypeClass(void)
{
	Detach_This_From_All(this, true);
	Warheads.Delete(this);
	AbstractTypePtrTracker.Delete(this);
}


bool WarheadTypeClass::Is_Scatter_Prevented(void) const
{
	return(PreventScatter < 0 ? Rule->PhobosGeneral.IsScatterPrevented : PreventScatter != 0);
}


/***********************************************************************************************
 * WarheadTypeClass::Read_INI -- Fetches the warhead data from the INI database.               *
 *                                                                                             *
 *    Use this routine to retrieve the data specific to this warhead type class object from    *
 *    the INI database specified. Typical use of this is when processing the rules.ini         *
 *    file.                                                                                    *
 *                                                                                             *
 * INPUT:   ini   -- Reference to the INI database to fetch the values from.                   *
 *                                                                                             *
 * OUTPUT:  bool; Was the warhead entry found and the data retrieved?                          *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/19/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool WarheadTypeClass::Read_INI(CCINIClass const & ini)
{
	if (ini.Is_Present(IniName)) {
		SpreadFactor = ini.Get_Int(Name(), "Spread", SpreadFactor);
		Particle = TGet_Class(ini, Name(), "Particle", Particle);

		IsConventional = ini.Get_Bool(Name(), "Conventional", IsConventional);
		IsWallDestroyer = ini.Get_Bool(Name(), "Wall", IsWallDestroyer);
		IsWoodDestroyer = ini.Get_Bool(Name(), "Wood", IsWoodDestroyer);
		IsTiberiumDestroyer = ini.Get_Bool(Name(), "Tiberium", IsTiberiumDestroyer);
		IsSparky = ini.Get_Bool(Name(), "Sparky", IsSparky);
		IsSonic = ini.Get_Bool(Name(), "Sonic", IsSonic);
		IsRocker = ini.Get_Bool(Name(), "Rocker", IsRocker);
		IsDirectRocker = ini.Get_Bool(Name(), "DirectRocker", IsDirectRocker);
		IsFire = ini.Get_Bool(Name(), "Fire", IsFire);
		IsBright = ini.Get_Bool(Name(), "Bright", IsBright);
		IsCLDisableRed = ini.Get_Bool(Name(), "CLDisableRed", IsCLDisableRed);
		IsCLDisableGreen = ini.Get_Bool(Name(), "CLDisableGreen", IsCLDisableGreen);
		IsCLDisableBlue = ini.Get_Bool(Name(), "CLDisableBlue", IsCLDisableBlue);

		ExplosionSet = TGet_TypeList<AnimTypeClass>(ini, Name(), "AnimList", ExplosionSet);

		InfantryDeath = ini.Get_Int(Name(), "InfDeath", InfantryDeath);
		InfDeathAnim = TGet_Class(ini, Name(), "InfDeathAnim", InfDeathAnim);
		PreImpactAnim = TGet_Class(ini, Name(), "PreImpactAnim", PreImpactAnim);
		IsPreImpactAnimMoves = ini.Get_Bool(Name(), "PreImpactAnim.Moves", IsPreImpactAnimMoves);

		Deform = ini.Get_Float(Name(), "Deform", Deform);
		DeformThreshhold = ini.Get_Int(Name(), "DeformThreshhold", DeformThreshhold);

		IsEMEffect = ini.Get_Bool(Name(), "EMEffect", IsEMEffect);

		IsWebby = ini.Get_Bool(Name(), "Webby", IsWebby);
		CellSpread = ini.Get_Float(Name(), "CellSpread", CellSpread);
		// gamemd stores PercentAtMax as a float32 truncated from the INI value (WarheadTypeClass reader).
		PercentAtMax = Read_Rules_Single(ini, Name(), "PercentAtMax", PercentAtMax);
		IsWallAbsoluteDestroyer = ini.Get_Bool(Name(), "WallAbsoluteDestroyer", IsWallAbsoluteDestroyer);
		if (ini.Is_Present(Name(), "BridgeAbsoluteDestroyer")) {
			BridgeAbsoluteDestroyer = ini.Get_Bool(Name(), "BridgeAbsoluteDestroyer", false) ? 1 : 0;
		}
		IsNukeMaker = ini.Get_Bool(Name(), "NukeMaker", IsNukeMaker);
		IsMindControl = ini.Get_Bool(Name(), "MindControl", IsMindControl);
		IsMindControlPermanent = ini.Get_Bool(Name(), "MindControl.Permanent", IsMindControlPermanent);
		IsTemporal = ini.Get_Bool(Name(), "Temporal", IsTemporal);
		TemporalHealthFactor = std::clamp(ini.Get_Float(Name(), "Temporal.HealthFactor", TemporalHealthFactor), 0.0, 1.0);
		IsRadiation = ini.Get_Bool(Name(), "Radiation", IsRadiation);
		IsParasite = ini.Get_Bool(Name(), "Parasite", IsParasite);
		IsCulling = ini.Get_Bool(Name(), "Culling", IsCulling);
		if (ini.Is_Present(Name(), "Culling.BelowHealth")) {
			int const below = ini.Get_Int(Name(), "Culling.BelowHealth", 0);
			CullingBelowHealth[0] = below;
			CullingBelowHealth[1] = below;
			CullingBelowHealth[2] = below;
		}
		CullingBelowHealth[0] = ini.Get_Int(Name(), "Culling.RookieBelowHealth", CullingBelowHealth[0]);
		CullingBelowHealth[1] = ini.Get_Int(Name(), "Culling.VeteranBelowHealth", CullingBelowHealth[1]);
		CullingBelowHealth[2] = ini.Get_Int(Name(), "Culling.EliteBelowHealth", CullingBelowHealth[2]);
		if (ini.Is_Present(Name(), "Culling.Chance")) {
			int const chance = ini.Get_Int(Name(), "Culling.Chance", 100);
			CullingChance[0] = chance;
			CullingChance[1] = chance;
			CullingChance[2] = chance;
		}
		CullingChance[0] = ini.Get_Int(Name(), "Culling.RookieChance", CullingChance[0]);
		CullingChance[1] = ini.Get_Int(Name(), "Culling.VeteranChance", CullingChance[1]);
		CullingChance[2] = ini.Get_Int(Name(), "Culling.EliteChance", CullingChance[2]);
		IsIvanBomb = ini.Get_Bool(Name(), "IvanBomb", IsIvanBomb);
		IsAffectsAllies = ini.Get_Bool(Name(), "AffectsAllies", IsAffectsAllies);
		IsAffectsEnemies = ini.Get_Bool(Name(), "AffectsEnemies", IsAffectsEnemies);
		IsPsychedelic = ini.Get_Bool(Name(), "Psychedelic", IsPsychedelic);
		IsPsychicDamage = ini.Get_Bool(Name(), "PsychicDamage", IsPsychicDamage);
		IsBullets = ini.Get_Bool(Name(), "Bullets", IsBullets);
		IsElectricAssault = ini.Get_Bool(Name(), "ElectricAssault", IsElectricAssault);
		ElectricAssaultLevel = ini.Get_Int(Name(), "ElectricAssaultLevel", ElectricAssaultLevel);
		IsAirstrike = ini.Get_Bool(Name(), "Airstrike", IsAirstrike);
		IsLocomotor = ini.Get_Bool(Name(), "IsLocomotor", IsLocomotor);
		IsPenetratesBunker = ini.Get_Bool(Name(), "PenetratesBunker", IsPenetratesBunker);
		Locomotor = ini.Get_ClassID(Name(), "Locomotor", Locomotor_By_Name(ini, Name(), Locomotor));
		IsPoison = ini.Get_Bool(Name(), "Poison", IsPoison);
		ShakeXlo = ini.Get_Int(Name(), "ShakeXlo", ShakeXlo);
		ShakeXhi = ini.Get_Int(Name(), "ShakeXhi", ShakeXhi);
		ShakeYlo = ini.Get_Int(Name(), "ShakeYlo", ShakeYlo);
		ShakeYhi = ini.Get_Int(Name(), "ShakeYhi", ShakeYhi);
		IsBombDisarm = ini.Get_Bool(Name(), "BombDisarm", IsBombDisarm);
		Paralyzes = ini.Get_Int(Name(), "Paralyzes", Paralyzes);
		IsCausesDelayKill = ini.Get_Bool(Name(), "CausesDelayKill", IsCausesDelayKill);
		DelayKillFrames = ini.Get_Int(Name(), "DelayKillFrames", DelayKillFrames);
		DelayKillAtMax = (float)ini.Get_Float(Name(), "DelayKillAtMax", DelayKillAtMax);
		CombatLightSize = (float)ini.Get_Float(Name(), "CombatLightSize", CombatLightSize);
		IsMalicious = ini.Get_Bool(Name(), "Malicious", IsMalicious);
		NukeFlashDuration = ini.Get_Int(Name(), "NukeFlash.Duration", NukeFlashDuration);
		// Ripple.Radius is the name older Ares rules use for IonCannon.Ripple; the newer name wins.
		IonRipple = ini.Get_Int(Name(), "Ripple.Radius", IonRipple);
		IonRipple = std::clamp(ini.Get_Int(Name(), "IonCannon.Ripple", IonRipple), 0, (int)IonBlastClass::WAVE_FRAMES);
		HasIonRipple = HasIonRipple || ini.Is_Present(Name(), "Ripple.Radius") || ini.Is_Present(Name(), "IonCannon.Ripple");
		IsIonCannon = ini.Get_Bool(Name(), "IonCannon", IsIonCannon);
		if (ini.Is_Present(Name(), "IonCannon.Damage")) {
			IonCannonDamage = ini.Get_Int(Name(), "IonCannon.Damage", IonCannonDamage);
			HasIonCannonDamage = true;
		}
		if (ini.Is_Present(Name(), "IonCannon.Warhead")) {
			IonCannonWarhead = TGet_Class(ini, Name(), "IonCannon.Warhead", (WarheadTypeClass *)NULL);
			HasIonCannonWarhead = true;
		}
		if (ini.Is_Present(Name(), "IonCannon.Blast")) {
			IonCannonBlast = TGet_Class(ini, Name(), "IonCannon.Blast", (AnimTypeClass *)NULL);
			HasIonCannonBlast = true;
		}
		if (ini.Is_Present(Name(), "IonCannon.Beam")) {
			IonCannonBeam = TGet_Class(ini, Name(), "IonCannon.Beam", (AnimTypeClass *)NULL);
			HasIonCannonBeam = true;
		}
		IsIonCannonRock = ini.Get_Bool(Name(), "IonCannon.Rock", IsIonCannonRock);
		IsMakesDisguise = ini.Get_Bool(Name(), "MakesDisguise", IsMakesDisguise);
		if (IsWebby) {
			WebDuration = ini.Get_Int(Name(), "WebDuration", WebDuration);
			WebDurationVariation = ini.Get_Int(Name(), "WebDurationVariation", WebDurationVariation);
			WebRadius = ini.Get_Int(Name(), "WebRadius", WebRadius);
		}
		LimpetFactor = ini.Get_Float(Name(), "LimpetFactor", LimpetFactor);

		ProneDamage = ini.Get_Float(Name(), "ProneDamage", ProneDamage);
		DeployedDamage = ini.Get_Float(Name(), "Damage.Deployed", DeployedDamage);
		IsVeinhole = ini.Get_Bool(Name(), "Veinhole", IsVeinhole);
		IsKillDriver = ini.Get_Bool(Name(), "KillDriver", IsKillDriver);
		if (ini.Is_Present(Name(), "PreventScatter")) {
			PreventScatter = ini.Get_Bool(Name(), "PreventScatter", false) ? 1 : 0;
		}
		IsEffectsRequireDamage = ini.Get_Bool(Name(), "EffectsRequireDamage", IsEffectsRequireDamage);
		IsRelativeDamage = ini.Get_Bool(Name(), "RelativeDamage", IsRelativeDamage);
		RelativeDamageBuildings = std::clamp(ini.Get_Int(Name(), "RelativeDamage.Buildings", RelativeDamageBuildings), -100, 100);
		RelativeDamageAircraft = std::clamp(ini.Get_Int(Name(), "RelativeDamage.Aircraft", RelativeDamageAircraft), -100, 100);
		RelativeDamageInfantry = std::clamp(ini.Get_Int(Name(), "RelativeDamage.Infantry", RelativeDamageInfantry), -100, 100);
		RelativeDamageVehicles = std::clamp(ini.Get_Int(Name(), "RelativeDamage.Vehicles", RelativeDamageVehicles), -100, 100);
		RelativeDamageTerrain = std::clamp(ini.Get_Int(Name(), "RelativeDamage.Terrain", RelativeDamageTerrain), -100, 100);
		FlashDuration = ini.Get_Int(Name(), "Flash.Duration", FlashDuration);
		IsAllowZeroDamage = ini.Get_Bool(Name(), "AllowZeroDamage", IsAllowZeroDamage);
		IsEffectsRequireVerses = ini.Get_Bool(Name(), "EffectsRequireVerses", IsEffectsRequireVerses);
		EMPDuration = ini.Get_Int(Name(), "EMP.Duration", EMPDuration);
		EMPCap = ini.Get_Int(Name(), "EMP.Cap", EMPCap);
		SonarDuration = ini.Get_Int(Name(), "Sonar.Duration", SonarDuration);
		EMPSparkles = TGet_Class(ini, Name(), "EMP.Sparkles", EMPSparkles);
		IronCurtainDuration = ini.Get_Int(Name(), "IronCurtain.Duration", IronCurtainDuration);
		IronCurtainCap = ini.Get_Int(Name(), "IronCurtain.Cap", IronCurtainCap);
		if (ini.Is_Present(Name(), "IronCurtain.Flash")) {
			IronCurtainFlash = ini.Get_Bool(Name(), "IronCurtain.Flash", IronCurtainFlash > 0) ? 1 : 0;
		}
		DisableWeaponsDuration = ini.Get_Int(Name(), "DisableWeapons.Duration", DisableWeaponsDuration);
		CellSpreadMaxAffect = ini.Get_Int(Name(), "CellSpread.MaxAffect", CellSpreadMaxAffect);
		IsUnitLostSuppress = ini.Get_Bool(Name(), "UnitLost.Suppress", IsUnitLostSuppress);
		IsRemoveDisguise = ini.Get_Bool(Name(), "RemoveDisguise", IsRemoveDisguise);
		if (ini.Is_Present(Name(), "CombatAlert.Suppress")) {
			CombatAlertSuppress = ini.Get_Bool(Name(), "CombatAlert.Suppress", false) ? 1 : 0;
		}
		IsRemoveMindControl = ini.Get_Bool(Name(), "RemoveMindControl", IsRemoveMindControl);
		if (ini.Is_Present(Name(), "RemoveMindControl.Silent")) {
			RemoveMindControlSilent = ini.Get_Bool(Name(), "RemoveMindControl.Silent", false) ? 1 : 0;
		}
		if (ini.Is_Present(Name(), "DecloakDamagedTargets")) {
			DecloakDamagedTargets = ini.Get_Bool(Name(), "DecloakDamagedTargets", true) ? 1 : 0;
		}
		KeyTable::Read(Keys, ini, Name());
		Effects.Read(ini, Name());
		Kills.Read(ini, Name());
		KeyTable::Read(Blast, ini, Name());
		KeyTable::Read(Hold, ini, Name());
		Shot.Read(ini, Name());
		KeyTable::Read(Debris, ini, Name());
		Read_Launch_SW_INI(ini);
		Read_Money_INI(ini);
		Read_Shield_INI(ini);
		Read_Crit_INI(ini);
		Read_Effect_Attach_INI(ini);
		if (ini.Is_Present(Name(), "DieSound.Override")) {
			IsDieSoundOverridden = true;
			DieSoundOverride = ini.Get_VocType(Name(), "DieSound.Override", VOC_NONE);
		}
		if (ini.Is_Present(Name(), "VoiceDie.Override")) {
			IsVoiceDieOverridden = true;
			VoiceDieOverride = ini.Get_VocType(Name(), "VoiceDie.Override", VOC_NONE);
		}
		// An earlier explicit AffectsOwner stays through a later pass that does not name it (as Phobos does).
		if (ini.Is_Present(Name(), "AffectsOwner")) {
			IsAffectsOwnerSet = true;
			IsAffectsOwner = ini.Get_Bool(Name(), "AffectsOwner", IsAffectsOwner);
		} else if (!IsAffectsOwnerSet) {
			IsAffectsOwner = IsAffectsAllies;
		}
		DeathWeaponSuppress = ini.Get_TechnoType_List(Name(), "DeathWeapon.Suppress", DeathWeaponSuppress);
		IsDeathWeaponSuppressVehicles = ini.Get_Bool(Name(), "DeathWeapon.SuppressVehicles", IsDeathWeaponSuppressVehicles);
		IsDeathWeaponSuppressInfantry = ini.Get_Bool(Name(), "DeathWeapon.SuppressInfantry", IsDeathWeaponSuppressInfantry);
		KillDriverBelowPercent = ini.Get_Float(Name(), "KillDriver.KillBelowPercent", KillDriverBelowPercent);
		KillDriverChance = ini.Get_Float(Name(), "KillDriver.Chance", KillDriverChance);
		IsKillDriverRemoveVeterancy = ini.Get_Bool(Name(), "KillDriver.RemoveVeterancy", IsKillDriverRemoveVeterancy);
		DamageAirThreshold = ini.Get_Int(Name(), "DamageAirThreshold", DamageAirThreshold);
		{
			char owner[32];
			if (ini.Get_String(Name(), "KillDriver.Owner", "", owner, sizeof(owner)) && owner[0] != '\0') {
				if (stricmp(owner, "civilian") == 0) {
					KillDriverOwner = KILLDRIVER_OWNER_CIVILIAN;
				} else if (stricmp(owner, "neutral") == 0) {
					KillDriverOwner = KILLDRIVER_OWNER_NEUTRAL;
				} else if (stricmp(owner, "special") == 0) {
					KillDriverOwner = KILLDRIVER_OWNER_SPECIAL;
				}
			}
		}
		MaxDebris = ini.Get_Int(Name(), "MaxDebris", MaxDebris);
		MinDebris = ini.Get_Int(Name(), "MinDebris", MinDebris);
		if (MinDebris < 0) {
			MinDebris = 0;
		}
		if (MaxDebris < MinDebris) {
			MaxDebris = MinDebris;
		}
		DebrisTypes = TGet_TypeList<VoxelAnimTypeClass>(ini, Name(), "DebrisTypes", DebrisTypes);
		DebrisMaximums = ini.Get_IntList(Name(), "DebrisMaximums", DebrisMaximums);
		AttachEffect.Animation = TGet_Class(ini, Name(), "AttachEffect.Animation", AttachEffect.Animation);
		AttachEffect.Duration = ini.Get_Int(Name(), "AttachEffect.Duration", AttachEffect.Duration);
		AttachEffect.IsTemporalHidesAnim = ini.Get_Bool(Name(), "AttachEffect.TemporalHidesAnim", AttachEffect.IsTemporalHidesAnim);
		AttachEffect.SpeedMultiplier = ini.Get_Float(Name(), "AttachEffect.SpeedMultiplier", AttachEffect.SpeedMultiplier);
		AttachEffect.ArmorMultiplier = ini.Get_Float(Name(), "AttachEffect.ArmorMultiplier", AttachEffect.ArmorMultiplier);
		AttachEffect.FirepowerMultiplier = ini.Get_Float(Name(), "AttachEffect.FirepowerMultiplier", AttachEffect.FirepowerMultiplier);
		AttachEffect.ROFMultiplier = ini.Get_Float(Name(), "AttachEffect.ROFMultiplier", AttachEffect.ROFMultiplier);
		AttachEffect.IsCloakable = ini.Get_Bool(Name(), "AttachEffect.Cloakable", AttachEffect.IsCloakable);
		AttachEffect.IsForceDecloak = ini.Get_Bool(Name(), "AttachEffect.ForceDecloak", AttachEffect.IsForceDecloak);
		AttachEffect.IsDiscardOnEntry = ini.Get_Bool(Name(), "AttachEffect.DiscardOnEntry", AttachEffect.IsDiscardOnEntry);
		AttachEffect.IsPenetratesIronCurtain = ini.Get_Bool(Name(), "AttachEffect.PenetratesIronCurtain", AttachEffect.IsPenetratesIronCurtain);
		AttachEffect.IsCumulative = ini.Get_Bool(Name(), "AttachEffect.Cumulative", AttachEffect.IsCumulative);
		AttachEffect.IsAnimResetOnReapply = ini.Get_Bool(Name(), "AttachEffect.AnimResetOnReapply", AttachEffect.IsAnimResetOnReapply);

		Size_Armor_Tables();

		char buffer[128];
		bool const reads_verses = !Rule->IsKeepWarheadVerses || ini.Is_Present(Name(), "Verses");
		if (reads_verses && ini.Get_String(Name(), "Verses", "100%,100%,100%,100%,100%,100%,100%,100%,100%,100%,100%", buffer, sizeof(buffer))) {
			char * aval = strtok(buffer, ",");
			// A list shorter than the armor types leaves the rest unchanged; Yuri's Revenge
			// crashes on one.
			for (int armor = ARMOR_FIRST; armor < ARMOR_COUNT && aval != NULL; armor++) {
				double percent = _Parse_Percentage(aval);
				Modifier[armor] = percent;
				aval = strtok(NULL, ",");
			}
		}

		// Versus.<armor> and its targeting switches, for declared armor types and the original eleven alike (Ares).
		// An armor type that no Versus key of this section starts with is passed over, since none of its keys is
		// present; a name too long for every key to fit the buffer below is looked up as before.
		std::vector<std::string_view> const versus = ini.Entry_Names_With_Prefix(Name(), "Versus.");
		for (int armor = ARMOR_FIRST; !versus.empty() && armor < Armor_Type_Count(); armor++) {
			char key[96];
			char const * armorname = Armor_Type_Name(ArmorType(armor));

			if (std::strlen(armorname) < sizeof(key) - sizeof("Versus..PassiveAcquire")
				&& std::none_of(versus.begin(), versus.end(), [armorname](std::string_view rest) {return(rest.starts_with(armorname));})) {
				continue;
			}

			snprintf(key, sizeof(key), "Versus.%s", armorname);
			if (ini.Get_String(Name(), key, "", buffer, sizeof(buffer)) && buffer[0] != '\0') {
				Modifier[armor] = _Parse_Percentage(buffer);
				IsModifierSet[armor] = true;
			}

			static char const * const SWITCHES[3] = {"ForceFire", "Retaliate", "PassiveAcquire"};
			std::vector<signed char> * tables[3] = {&ForceFire, &Retaliate, &PassiveAcquire};
			for (int which = 0; which < 3; which++) {
				snprintf(key, sizeof(key), "Versus.%s.%s", armorname, SWITCHES[which]);
				if (ini.Is_Present(Name(), key)) {
					(*tables[which])[armor] = ini.Get_Bool(Name(), key, true) ? 1 : 0;
				}
			}
		}

		IsOrganic = (Modifier[ARMOR_MEDIUM] == 0 && Modifier[ARMOR_WOOD] == 0);

		return(true);
	}
	return(false);
}


/// <summary>
/// Adds this warhead's data to the game state checksum.
/// This routine is used by the multiplayer sync check to prove that every machine in the
/// game is playing with the same warhead rules.
/// </summary>
void WarheadTypeClass::Compute_CRC(CRCEngine &crc) const
{
	BASECLASS::Compute_CRC(crc);
	crc(SpreadFactor);
	crc(IsWallDestroyer);
	crc(IsWoodDestroyer);
	crc(IsTiberiumDestroyer);
	crc(IsOrganic);
	crc(IsSparky);
	crc(IsSonic);
	crc(IsFire);
	crc(IsConventional);
	crc(IsRocker);
	crc(IsDirectRocker);
	crc(IsBright);
	crc(IsCLDisableRed);
	crc(IsCLDisableGreen);
	crc(IsCLDisableBlue);
	crc(Deform);
	crc(DeformThreshhold);
	crc(ProneDamage);
	crc(IsVeinhole);
	crc(IsCulling);
	crc(IsAffectsEnemies);
	crc(IsKillDriver);
	crc(int(KillDriverOwner));
	crc(KillDriverBelowPercent);
	crc(KillDriverChance);
	crc(IsKillDriverRemoveVeterancy);
	crc(DamageAirThreshold);
	crc(Is_Scatter_Prevented());
	KeyTable::Compute_CRC(Keys, crc);
	Effects.Compute_CRC(crc);
	KeyTable::Compute_CRC(Kills, crc);
	KeyTable::Compute_CRC(Blast, crc);
	KeyTable::Compute_CRC(Hold, crc);
	KeyTable::Compute_CRC(Shot, crc);
	KeyTable::Compute_CRC(Debris, crc);
	crc(IsEffectsRequireDamage);
	crc(IsEffectsRequireVerses);
	crc(EMPDuration);
	crc(SonarDuration);
	crc(EMPCap);
	crc(IronCurtainDuration);
	crc(IronCurtainCap);
	crc(IronCurtainFlash);
	crc(DisableWeaponsDuration);
	crc(CellSpreadMaxAffect);
	crc(TemporalHealthFactor);
	crc(FlashDuration);
	crc(IsAllowZeroDamage);
	crc(IsRelativeDamage);
	crc(RelativeDamageBuildings);
	crc(RelativeDamageAircraft);
	crc(RelativeDamageInfantry);
	crc(RelativeDamageVehicles);
	crc(IsUnitLostSuppress);
	crc(IsAffectsOwner);
	crc(DeathWeaponSuppress.Count());
	crc(IsDeathWeaponSuppressVehicles);
	crc(IsDeathWeaponSuppressInfantry);
	crc(IsMindControlPermanent);
	if (!LaunchSW.empty()) {
		crc((int)LaunchSW.size());
		crc(IsLaunchSWRealLaunch);
		crc(IsLaunchSWIgnoreInhibitors);
		crc(IsLaunchSWIgnoreDesignators);
	}
	if (TransactMoney != 0) {
		crc(TransactMoney);
	}
	crc(InfDeathAnim != NULL);
	crc(PreImpactAnim != NULL);
	crc(MaxDebris);
	crc(MinDebris);
	crc(DebrisTypes.Count());
	crc(DebrisMaximums.Count());
	for (int armor = ARMOR_FIRST; armor < (int)Modifier.size(); armor++) {
		crc(Modifier[armor]);
		crc(int(ForceFire[armor]));
		crc(int(Retaliate[armor]));
		crc(int(PassiveAcquire[armor]));
	}

	crc(ExplosionSet.Count());
	crc(InfantryDeath);
	AttachEffect.Compute_CRC(crc);
}


ClassID WarheadTypeClass::Class_ID(void) const
{
	return(ClassID_WarheadTypeClass);
}


/// <summary>
/// Gives the armor tables an entry for every armor type known now, starting new entries at
/// 100% with their targeting switches following the multiplier.
/// </summary>
void WarheadTypeClass::Size_Armor_Tables(void)
{
	size_t const count = (size_t)Armor_Type_Count();
	if (Modifier.size() < count) {
		Modifier.resize(count, 1.0);
		IsModifierSet.resize(count, false);
		ForceFire.resize(count, -1);
		Retaliate.resize(count, -1);
		PassiveAcquire.resize(count, -1);
	}
}


// A declared armor type without its own Versus.<armor> follows its [ArmorTypes] default.
/// <summary>
/// Does freeing an object from mind control through this warhead skip the release sound (Phobos
/// RemoveMindControl.Silent)? A warhead that does not set it uses [AudioVisual] RemoveMindControl.Silent, or
/// MindControl.Permanent.ReplaceSilent when a permanent capture takes the object over.
/// </summary>
bool WarheadTypeClass::Is_Mind_Control_Removal_Silent(bool permanent) const
{
	return(PhobosRules::Set_Or(RemoveMindControlSilent, permanent ? Rule->IsMindControlPermanentReplaceSilent : Rule->IsRemoveMindControlSilent));
}


/// <summary>
/// Does a hit from this warhead make a cloaked object it damages shimmer out of its cloak (Phobos
/// DecloakDamagedTargets, [General] DecloakDamagedTargets when the warhead does not set it)?
/// </summary>
bool WarheadTypeClass::Is_Decloaking_Damaged_Targets(void) const
{
	return(PhobosRules::Set_Or(DecloakDamagedTargets, Rule->IsDecloakDamagedTargets));
}


// Reads LaunchSW and its switches (Phobos); a key the section leaves out keeps its value. A name that is no super weapon
// type is dropped.
void WarheadTypeClass::Read_Launch_SW_INI(CCINIClass const & ini)
{
	if (ini.Is_Present(Name(), "LaunchSW")) {
		LaunchSW.clear();
		for (std::string const & name : Split_List(ini.Get_String(Name(), "LaunchSW"), ',', TRIM_SPACE_TAB, true)) {
			SuperWeaponType const type = SuperWeaponTypeClass::From_Name(name.c_str());
			if (type != SUPER_NONE) {
				LaunchSW.push_back((int)type);
			}
		}
	}
	IsLaunchSWRealLaunch = ini.Get_Bool(Name(), "LaunchSW.RealLaunch", IsLaunchSWRealLaunch);
	IsLaunchSWIgnoreInhibitors = ini.Get_Bool(Name(), "LaunchSW.IgnoreInhibitors", IsLaunchSWIgnoreInhibitors);
	IsLaunchSWIgnoreDesignators = ini.Get_Bool(Name(), "LaunchSW.IgnoreDesignators", IsLaunchSWIgnoreDesignators);
}


/// <summary>
/// Fires each LaunchSW weapon for the house at the cell of the burst, in the order listed.
/// </summary>
void WarheadTypeClass::Launch_Super_Weapons(Coord const & coord, HouseClass * house) const
{
	if (house == NULL) {
		return;
	}
	for (int const type : LaunchSW) {
		if (type < house->SuperWeapon.Count()) {
			SuperClass * const super = house->SuperWeapon[type];
			int const money = super->Class->Keys.MoneyAmount;
			if (super->Launch_From_Warhead(coord.As_Cell(), IsLaunchSWRealLaunch, IsLaunchSWIgnoreInhibitors, IsLaunchSWIgnoreDesignators) && LaunchSWDisplayMoney.Shown(false)) {
				Add_Flying_Money(money, NULL, house, LaunchSWDisplayMoney.Allowed_Houses(PhobosRules::HOUSE_ALL), coord, LaunchSWDisplayMoney.Offset());
			}
		}
	}
}


// Reads TransactMoney, LaunchSW.DisplayMoney and their display keys (Phobos); a key the section leaves out keeps its value.
void WarheadTypeClass::Read_Money_INI(CCINIClass const & ini)
{
	LaunchSWDisplayMoney.Read(ini, Name(), "LaunchSW.DisplayMoney");
	TransactMoney = ini.Get_Int(Name(), "TransactMoney", TransactMoney);
	TransactMoneyDisplay.Read(ini, Name(), "TransactMoney.Display");
	IsTransactMoneyDisplayAtFirer = ini.Get_Bool(Name(), "TransactMoney.Display.AtFirer", IsTransactMoneyDisplayAtFirer);
}


/// <summary>
/// Gives the house the TransactMoney credits, or takes them when negative, and shows them as floating text when
/// TransactMoney.Display is set: at the blast, or at the firer with AtFirer when the firer is known.
/// </summary>
void WarheadTypeClass::Transact_Money(Coord const & coord, HouseClass * house, TechnoClass const * firer) const
{
	if (TransactMoney == 0 || house == NULL) {
		return;
	}
	if (TransactMoney > 0) {
		house->Earn_Money(TransactMoney);
	} else {
		house->Spend_Money(-TransactMoney);
	}
	if (TransactMoneyDisplay.Shown(false)) {
		Coord const where = IsTransactMoneyDisplayAtFirer && firer != NULL ? firer->Center_Coord() : coord;
		Add_Flying_Money(TransactMoney, NULL, house, TransactMoneyDisplay.Allowed_Houses(PhobosRules::HOUSE_ALL), where, TransactMoneyDisplay.Offset());
	}
}


// Reads the Shield.* keys (Phobos); a key the section leaves out keeps its value.
void WarheadTypeClass::Read_Shield_INI(CCINIClass const & ini)
{
	IsShieldPenetrate = ini.Get_Bool(Name(), "Shield.Penetrate", IsShieldPenetrate);
	IsShieldBreak = ini.Get_Bool(Name(), "Shield.Break", IsShieldBreak);
	ShieldBreakAnim = TGet_TypeList<AnimTypeClass>(ini, Name(), "Shield.BreakAnim", ShieldBreakAnim);
	ShieldHitAnim = TGet_TypeList<AnimTypeClass>(ini, Name(), "Shield.HitAnim", ShieldHitAnim);
	IsShieldSkipHitAnim = ini.Get_Bool(Name(), "Shield.SkipHitAnim", IsShieldSkipHitAnim);
	IsShieldHitFlash = ini.Get_Bool(Name(), "Shield.HitFlash", IsShieldHitFlash);
	ShieldBreakWeapon = TGet_Class<WeaponTypeClass>(ini, Name(), "Shield.BreakWeapon", ShieldBreakWeapon);
	if (ini.Is_Present(Name(), "Shield.AbsorbPercent")) {
		ShieldAbsorbPercent = ini.Get_Double(Name(), "Shield.AbsorbPercent", 1.0);
	}
	if (ini.Is_Present(Name(), "Shield.PassPercent")) {
		ShieldPassPercent = ini.Get_Double(Name(), "Shield.PassPercent", 0.0);
	}
	if (ini.Is_Present(Name(), "Shield.ReceivedDamage.Minimum")) {
		ShieldReceivedDamageMinimum = ini.Get_Int(Name(), "Shield.ReceivedDamage.Minimum", INT_MIN);
	}
	if (ini.Is_Present(Name(), "Shield.ReceivedDamage.Maximum")) {
		ShieldReceivedDamageMaximum = ini.Get_Int(Name(), "Shield.ReceivedDamage.Maximum", INT_MAX);
	}
	ShieldReceivedDamageMinMultiplier = ini.Get_Double(Name(), "Shield.ReceivedDamage.MinMultiplier", ShieldReceivedDamageMinMultiplier);
	ShieldReceivedDamageMaxMultiplier = ini.Get_Double(Name(), "Shield.ReceivedDamage.MaxMultiplier", ShieldReceivedDamageMaxMultiplier);
	ShieldAffectTypes = Get_Shield_Type_List(ini, Name(), "Shield.AffectTypes", ShieldAffectTypes);
	ShieldPenetrateTypes = Get_Shield_Type_List(ini, Name(), "Shield.Penetrate.Types", ShieldPenetrateTypes);
	ShieldBreakTypes = Get_Shield_Type_List(ini, Name(), "Shield.Break.Types", ShieldBreakTypes);

	ShieldRespawn.Duration = ini.Get_Int(Name(), "Shield.Respawn.Duration", ShieldRespawn.Duration);
	ShieldRespawn.Amount = ini.Get_Double(Name(), "Shield.Respawn.Amount", ShieldRespawn.Amount);
	if (ini.Is_Present(Name(), "Shield.Respawn.Rate")) {
		ShieldRespawn.Rate = (int)(ini.Get_Double(Name(), "Shield.Respawn.Rate", -1.0) * 900.0);
	}
	if (ini.Is_Present(Name(), "Shield.Respawn.RestartInCombat")) {
		ShieldRespawn.IsRestartInCombat = ini.Get_Bool(Name(), "Shield.Respawn.RestartInCombat", true);
	}
	ShieldRespawn.RestartInCombatDelay = ini.Get_Int(Name(), "Shield.Respawn.RestartInCombatDelay", ShieldRespawn.RestartInCombatDelay);
	ShieldRespawn.IsRestartTimer = ini.Get_Bool(Name(), "Shield.Respawn.RestartTimer", ShieldRespawn.IsRestartTimer);
	ShieldRespawn.Anim = TGet_TypeList<AnimTypeClass>(ini, Name(), "Shield.Respawn.Anim", ShieldRespawn.Anim);
	ShieldRespawn.Weapon = TGet_Class<WeaponTypeClass>(ini, Name(), "Shield.Respawn.Weapon", ShieldRespawn.Weapon);
	ShieldRespawn.Types = Get_Shield_Type_List(ini, Name(), "Shield.Respawn.Types", ShieldRespawn.Types);

	ShieldSelfHealing.Duration = ini.Get_Int(Name(), "Shield.SelfHealing.Duration", ShieldSelfHealing.Duration);
	ShieldSelfHealing.Amount = ini.Get_Double(Name(), "Shield.SelfHealing.Amount", ShieldSelfHealing.Amount);
	if (ini.Is_Present(Name(), "Shield.SelfHealing.Rate")) {
		ShieldSelfHealing.Rate = (int)(ini.Get_Double(Name(), "Shield.SelfHealing.Rate", -1.0) * 900.0);
	}
	if (ini.Is_Present(Name(), "Shield.SelfHealing.RestartInCombat")) {
		ShieldSelfHealing.IsRestartInCombat = ini.Get_Bool(Name(), "Shield.SelfHealing.RestartInCombat", true);
	}
	ShieldSelfHealing.RestartInCombatDelay = ini.Get_Int(Name(), "Shield.SelfHealing.RestartInCombatDelay", ShieldSelfHealing.RestartInCombatDelay);
	ShieldSelfHealing.IsRestartTimer = ini.Get_Bool(Name(), "Shield.SelfHealing.RestartTimer", ShieldSelfHealing.IsRestartTimer);
	ShieldSelfHealing.Types = Get_Shield_Type_List(ini, Name(), "Shield.SelfHealing.Types", ShieldSelfHealing.Types);

	ShieldAttach.AttachTypes = Get_Shield_Type_List(ini, Name(), "Shield.AttachTypes", ShieldAttach.AttachTypes);
	ShieldAttach.RemoveTypes = Get_Shield_Type_List(ini, Name(), "Shield.RemoveTypes", ShieldAttach.RemoveTypes);
	ShieldAttach.IsRemoveAll = ini.Get_Bool(Name(), "Shield.RemoveAll", ShieldAttach.IsRemoveAll);
	ShieldAttach.IsReplaceOnly = ini.Get_Bool(Name(), "Shield.ReplaceOnly", ShieldAttach.IsReplaceOnly);
	ShieldAttach.IsReplaceNonRespawning = ini.Get_Bool(Name(), "Shield.ReplaceNonRespawning", ShieldAttach.IsReplaceNonRespawning);
	ShieldAttach.MinimumReplaceDelay = ini.Get_Int(Name(), "Shield.MinimumReplaceDelay", ShieldAttach.MinimumReplaceDelay);
	ShieldAttach.IsInheritStateOnReplace = ini.Get_Bool(Name(), "Shield.InheritStateOnReplace", ShieldAttach.IsInheritStateOnReplace);
}


// Reads the Crit.* keys (Phobos); a key the section leaves out keeps its value.
void WarheadTypeClass::Read_Crit_INI(CCINIClass const & ini)
{
	CritRules & crit = Crit;
	crit.Chance = ini.Get_Double(Name(), "Crit.Chance", crit.Chance);
	if (ini.Is_Present(Name(), "Crit.ApplyChancePerTarget")) {
		crit.ApplyChancePerTarget = ini.Get_Bool(Name(), "Crit.ApplyChancePerTarget", false) ? 1 : 0;
	}
	crit.ExtraDamage = ini.Get_Int(Name(), "Crit.ExtraDamage", crit.ExtraDamage);
	if (ini.Is_Present(Name(), "Crit.ExtraDamage.ApplyFirepowerMult")) {
		crit.ExtraDamageApplyFirepowerMult = ini.Get_Bool(Name(), "Crit.ExtraDamage.ApplyFirepowerMult", false) ? 1 : 0;
	}
	crit.Warhead = TGet_Class(ini, Name(), "Crit.Warhead", crit.Warhead);
	crit.IsWarheadFullDetonation = ini.Get_Bool(Name(), "Crit.Warhead.FullDetonation", crit.IsWarheadFullDetonation);
	crit.AffectsTarget = Get_Affected_Targets(ini, Name(), "Crit.AffectsTarget", crit.AffectsTarget);
	crit.AffectsHouses = Get_Affected_Houses(ini, Name(), "Crit.AffectsHouse", crit.AffectsHouses);
	crit.AffectsBelowPercent = ini.Get_Double(Name(), "Crit.AffectsBelowPercent", crit.AffectsBelowPercent);
	crit.AffectsAbovePercent = ini.Get_Double(Name(), "Crit.AffectsAbovePercent", crit.AffectsAbovePercent);
	crit.AnimList = TGet_TypeList<AnimTypeClass>(ini, Name(), "Crit.AnimList", crit.AnimList);
	if (ini.Is_Present(Name(), "Crit.AnimList.PickRandom")) {
		crit.AnimListPickRandom = ini.Get_Bool(Name(), "Crit.AnimList.PickRandom", false) ? 1 : 0;
	}
	if (ini.Is_Present(Name(), "Crit.AnimList.CreateAll")) {
		crit.AnimListCreateAll = ini.Get_Bool(Name(), "Crit.AnimList.CreateAll", false) ? 1 : 0;
	}
	crit.ActiveChanceAnims = TGet_TypeList<AnimTypeClass>(ini, Name(), "Crit.ActiveChanceAnims", crit.ActiveChanceAnims);
	if (ini.Is_Present(Name(), "Crit.AnimOnAffectedTargets")) {
		crit.AnimOnAffectedTargets = ini.Get_Bool(Name(), "Crit.AnimOnAffectedTargets", false) ? 1 : 0;
	}
	if (ini.Is_Present(Name(), "Crit.SuppressWhenIntercepted")) {
		crit.SuppressWhenIntercepted = ini.Get_Bool(Name(), "Crit.SuppressWhenIntercepted", false) ? 1 : 0;
	}
}


// Reads the AttachEffect.* keys and the keys that suppress effect weapons (Phobos); a key the section leaves out keeps its value.
void WarheadTypeClass::Read_Effect_Attach_INI(CCINIClass const & ini)
{
	EffectAttachRules & rules = EffectAttach;
	rules.AttachTypes = Get_Effect_Type_List(ini, Name(), "AttachEffect.AttachTypes", rules.AttachTypes);
	rules.CumulativeSourceMaxCount = ini.Get_Int(Name(), "AttachEffect.CumulativeSourceMaxCount", rules.CumulativeSourceMaxCount);
	rules.IsCumulativeRefreshAll = ini.Get_Bool(Name(), "AttachEffect.CumulativeRefreshAll", rules.IsCumulativeRefreshAll);
	rules.IsCumulativeRefreshAllOnAttach = ini.Get_Bool(Name(), "AttachEffect.CumulativeRefreshAll.OnAttach", rules.IsCumulativeRefreshAllOnAttach);
	rules.IsCumulativeRefreshSameSourceOnly = ini.Get_Bool(Name(), "AttachEffect.CumulativeRefreshSameSourceOnly", rules.IsCumulativeRefreshSameSourceOnly);
	if (ini.Is_Present(Name(), "AttachEffect.ReplaceLongerDuration")) {
		rules.ReplaceLongerDuration = ini.Get_Bool(Name(), "AttachEffect.ReplaceLongerDuration", false) ? 1 : 0;
	}
	rules.RemoveTypes = Get_Effect_Type_List(ini, Name(), "AttachEffect.RemoveTypes", rules.RemoveTypes);
	rules.RemoveGroups = Get_Effect_Group_List(ini, Name(), "AttachEffect.RemoveGroups", rules.RemoveGroups);
	rules.CumulativeRemoveMinCounts = Get_Int_Vector(ini, Name(), "AttachEffect.CumulativeRemoveMinCounts", rules.CumulativeRemoveMinCounts);
	rules.CumulativeRemoveMaxCounts = Get_Int_Vector(ini, Name(), "AttachEffect.CumulativeRemoveMaxCounts", rules.CumulativeRemoveMaxCounts);
	rules.DurationOverrides = Get_Int_Vector(ini, Name(), "AttachEffect.DurationOverrides", rules.DurationOverrides);

	EffectSuppressRules & suppress = EffectSuppress;
	suppress.IsSuppressRevengeWeapons = ini.Get_Bool(Name(), "SuppressRevengeWeapons", suppress.IsSuppressRevengeWeapons);
	suppress.SuppressRevengeWeaponsTypes = TGet_TypeList<WeaponTypeClass>(ini, Name(), "SuppressRevengeWeapons.Types", suppress.SuppressRevengeWeaponsTypes);
	suppress.IsSuppressReflectDamage = ini.Get_Bool(Name(), "SuppressReflectDamage", suppress.IsSuppressReflectDamage);
	suppress.SuppressReflectDamageTypes = Get_Effect_Type_List(ini, Name(), "SuppressReflectDamage.Types", suppress.SuppressReflectDamageTypes);
	suppress.SuppressReflectDamageGroups = Get_Effect_Group_List(ini, Name(), "SuppressReflectDamage.Groups", suppress.SuppressReflectDamageGroups);
}


double WarheadTypeClass::Versus(ArmorType armor) const
{
	if (armor >= ARMOR_FIRST && armor < ARMOR_COUNT) {
		return(Modifier[armor]);
	}
	if (armor >= 0 && armor < (int)Modifier.size() && IsModifierSet[armor]) {
		return(Modifier[armor]);
	}
	ArmorType base;
	double fraction;
	if (Declared_Armor_Default(armor, base, fraction)) {
		return((base >= ARMOR_FIRST && base < armor) ? Versus(base) : fraction);
	}
	return(1.0);
}


// The switch value a targeting table holds for the armor: 0 or 1 when the table sets it, and negative when the
// caller must use the Versus fallback (the armor is outside the table or its entry is unset).
static int Table_Entry(std::vector<signed char> const & table, ArmorType armor)
{
	if (armor >= 0 && armor < (int)table.size()) {
		return(table[armor]);
	}
	return(-1);
}


/// <summary>
/// Frames the map-wide nuclear flash fades in when this warhead goes off, 0 for no flash. Without
/// NukeFlash.Duration only the warhead named NUKE flashes, for the 30 frames Yuri's Revenge uses.
/// </summary>
int WarheadTypeClass::Nuke_Flash_Duration(void) const
{
	if (NukeFlashDuration >= 0) {
		return(NukeFlashDuration);
	}
	return(stricmp(Name(), "NUKE") == 0 ? 30 : 0);
}


// Yuri's Revenge refuses to fire at an armor its warhead does nothing to (TechnoClass::GetFireError, 0x6FC3FE).
bool WarheadTypeClass::Can_Force_Fire(ArmorType armor) const
{
	int const entry = Table_Entry(ForceFire, armor);
	return(entry >= 0 ? entry != 0 : WarheadRules::Force_Fire_Default(Versus(armor)));
}


// Yuri's Revenge fires back only when the multiplier is above the single-precision 0.01 (TechnoClass::CanRetaliateToAttacker), which a 1% entry passes.
bool WarheadTypeClass::Can_Retaliate(ArmorType armor) const
{
	int const entry = Table_Entry(Retaliate, armor);
	return(entry >= 0 ? entry != 0 : WarheadRules::Retaliate_Default(Versus(armor)));
}


/// <summary>
/// Whether a blast of this warhead damages a bridge without the BridgeStrength roll and keeps damaging a span until it falls:
/// BridgeAbsoluteDestroyer (Ares), which defaults to yes for the IonCannonWarhead alone, as gamemd treats that warhead.
/// </summary>
bool WarheadTypeClass::Is_Bridge_Absolute_Destroyer(void) const
{
	return(BridgeAbsoluteDestroyer >= 0 ? BridgeAbsoluteDestroyer != 0 : this == Rule->IonCannonWarhead);
}


// Automatic targeting needs a multiplier above the single-precision 2%, so 1% is refused and 2% accepted (TechnoClass::CanAutoTargetObject, 0x6F7CA0).
bool WarheadTypeClass::Can_Passive_Acquire(ArmorType armor) const
{
	int const entry = Table_Entry(PassiveAcquire, armor);
	return(entry >= 0 ? entry != 0 : WarheadRules::Passive_Acquire_Default(Versus(armor)));
}


/// <summary>
/// Lists the members this warhead carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void WarheadTypeClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	stream.Serialize(Deform);
	stream.Serialize(Modifier);
	stream.Serialize(IsModifierSet);
	stream.Serialize(ForceFire);
	stream.Serialize(Retaliate);
	stream.Serialize(PassiveAcquire);
	stream.Serialize(ProneDamage);
	stream.Serialize(DeployedDamage);
	stream.Serialize(DeformThreshhold);
	stream.Serialize(ExplosionSet);
	stream.Serialize(InfantryDeath);
	stream.Serialize(SpreadFactor);
	stream.Serialize(WebDuration);
	stream.Serialize(WebDurationVariation);
	stream.Serialize(WebRadius);
	stream.Serialize(LimpetFactor);
	stream.Serialize(Particle);
	stream.Serialize(IsWallDestroyer);
	stream.Serialize(IsWebby);
	stream.Serialize(CellSpread);
	stream.Serialize(PercentAtMax);
	stream.Serialize(IsWallAbsoluteDestroyer);
	stream.Serialize(BridgeAbsoluteDestroyer);
	stream.Serialize(IsNukeMaker);
	stream.Serialize(IsMindControl);
	stream.Serialize(IsTemporal);
	stream.Serialize(IsRadiation);
	stream.Serialize(IsParasite);
	stream.Serialize(IsCulling);
	stream.Serialize(CullingBelowHealth[0]);
	stream.Serialize(CullingBelowHealth[1]);
	stream.Serialize(CullingBelowHealth[2]);
	stream.Serialize(CullingChance[0]);
	stream.Serialize(CullingChance[1]);
	stream.Serialize(CullingChance[2]);
	stream.Serialize(IsIvanBomb);
	stream.Serialize(IsAffectsAllies);
	stream.Serialize(IsAffectsEnemies);
	stream.Serialize(IsPsychedelic);
	stream.Serialize(IsPsychicDamage);
	stream.Serialize(IsBullets);
	stream.Serialize(IsElectricAssault);
	stream.Serialize(IsAirstrike);
	stream.Serialize(IsLocomotor);
	stream.Serialize(IsPenetratesBunker);
	stream.Serialize_Bytes(&Locomotor, sizeof(Locomotor));
	stream.Serialize(IsPoison);
	stream.Serialize(ShakeXlo);
	stream.Serialize(ShakeXhi);
	stream.Serialize(ShakeYlo);
	stream.Serialize(ShakeYhi);
	stream.Serialize(IsBombDisarm);
	stream.Serialize(Paralyzes);
	stream.Serialize(IsCausesDelayKill);
	stream.Serialize(DelayKillFrames);
	stream.Serialize(DelayKillAtMax);
	stream.Serialize(CombatLightSize);
	stream.Serialize(IsMalicious);
	stream.Serialize(IonRipple);
	stream.Serialize(HasIonRipple);
	stream.Serialize(IsIonCannon);
	stream.Serialize(HasIonCannonDamage);
	stream.Serialize(IonCannonDamage);
	stream.Serialize(HasIonCannonWarhead);
	stream.Serialize(IonCannonWarhead);
	stream.Serialize(HasIonCannonBlast);
	stream.Serialize(IonCannonBlast);
	stream.Serialize(HasIonCannonBeam);
	stream.Serialize(IonCannonBeam);
	stream.Serialize(IsIonCannonRock);
	stream.Serialize(NukeFlashDuration);
	stream.Serialize(IsMakesDisguise);
	stream.Serialize(IsWoodDestroyer);
	stream.Serialize(IsTiberiumDestroyer);
	stream.Serialize(IsOrganic);
	stream.Serialize(IsSparky);
	stream.Serialize(IsSonic);
	stream.Serialize(IsFire);
	stream.Serialize(IsConventional);
	stream.Serialize(IsRocker);
	stream.Serialize(IsDirectRocker);
	stream.Serialize(IsBright);
	stream.Serialize(IsCLDisableRed);
	stream.Serialize(IsCLDisableGreen);
	stream.Serialize(IsCLDisableBlue);
	stream.Serialize(IsEMEffect);
	stream.Serialize(IsVeinhole);
	stream.Serialize(MaxDebris);
	stream.Serialize(MinDebris);
	stream.Serialize(DebrisTypes);
	stream.Serialize(DebrisMaximums);
	stream.Serialize(AttachEffect);
	stream.Serialize(IsKillDriver);
	stream.Serialize_Bytes(&KillDriverOwner, sizeof(KillDriverOwner));
	stream.Serialize(KillDriverBelowPercent);
	stream.Serialize(KillDriverChance);
	stream.Serialize(IsKillDriverRemoveVeterancy);
	stream.Serialize(DamageAirThreshold);
	stream.Serialize(PreventScatter);
	stream.Serialize(InfDeathAnim);
	stream.Serialize(PreImpactAnim);
	stream.Serialize(IsPreImpactAnimMoves);
	stream.Serialize(IsEffectsRequireDamage);
	stream.Serialize(IsEffectsRequireVerses);
	stream.Serialize(EMPDuration);
	stream.Serialize(SonarDuration);
	stream.Serialize(EMPCap);
	stream.Serialize(EMPSparkles);
	stream.Serialize(IronCurtainDuration);
	stream.Serialize(IronCurtainCap);
	stream.Serialize(IronCurtainFlash);
	stream.Serialize(DisableWeaponsDuration);
	stream.Serialize(CellSpreadMaxAffect);
	stream.Serialize(TemporalHealthFactor);
	stream.Serialize(FlashDuration);
	stream.Serialize(IsAllowZeroDamage);
	stream.Serialize(IsRelativeDamage);
	stream.Serialize(RelativeDamageBuildings);
	stream.Serialize(RelativeDamageAircraft);
	stream.Serialize(RelativeDamageInfantry);
	stream.Serialize(RelativeDamageVehicles);
	stream.Serialize(RelativeDamageTerrain);
	stream.Serialize(IsUnitLostSuppress);
	stream.Serialize(IsRemoveDisguise);
	stream.Serialize(CombatAlertSuppress);
	stream.Serialize(IsRemoveMindControl);
	stream.Serialize(RemoveMindControlSilent);
	stream.Serialize(DecloakDamagedTargets);
	stream.Serialize(LaunchSW);
	stream.Serialize(IsLaunchSWRealLaunch);
	stream.Serialize(IsLaunchSWIgnoreInhibitors);
	stream.Serialize(IsLaunchSWIgnoreDesignators);
	stream.Serialize(LaunchSWDisplayMoney);
	stream.Serialize(TransactMoney);
	stream.Serialize(TransactMoneyDisplay);
	stream.Serialize(IsTransactMoneyDisplayAtFirer);
	stream.Serialize(IsShieldPenetrate);
	stream.Serialize(IsShieldBreak);
	stream.Serialize(ShieldBreakAnim);
	stream.Serialize(ShieldHitAnim);
	stream.Serialize(IsShieldSkipHitAnim);
	stream.Serialize(IsShieldHitFlash);
	stream.Serialize(ShieldBreakWeapon);
	stream.Serialize(ShieldAbsorbPercent);
	stream.Serialize(ShieldPassPercent);
	stream.Serialize(ShieldReceivedDamageMinimum);
	stream.Serialize(ShieldReceivedDamageMaximum);
	stream.Serialize(ShieldReceivedDamageMinMultiplier);
	stream.Serialize(ShieldReceivedDamageMaxMultiplier);
	stream.Serialize(ShieldAffectTypes);
	stream.Serialize(ShieldPenetrateTypes);
	stream.Serialize(ShieldBreakTypes);
	stream.Serialize(ShieldRespawn);
	stream.Serialize(ShieldSelfHealing);
	stream.Serialize(ShieldAttach);
	stream.Serialize(Crit);
	stream.Serialize(EffectAttach);
	stream.Serialize(EffectSuppress);
	stream.Serialize(IsDieSoundOverridden);
	stream.Serialize(DieSoundOverride);
	stream.Serialize(IsVoiceDieOverridden);
	stream.Serialize(VoiceDieOverride);
	stream.Serialize(IsAffectsOwner);
	stream.Serialize(IsAffectsOwnerSet);
	stream.Serialize(DeathWeaponSuppress);
	stream.Serialize(IsDeathWeaponSuppressVehicles);
	stream.Serialize(IsDeathWeaponSuppressInfantry);
	stream.Serialize(IsMindControlPermanent);
	if (stream.Revision() >= PHOBOS_KEYS_REVISION) {
		stream.Serialize(ElectricAssaultLevel);
		KeyTable::Serialize(Keys, stream);
		Effects.Serialize(stream);
		KeyTable::Serialize(Kills, stream);
		KeyTable::Serialize(Blast, stream);
		KeyTable::Serialize(Hold, stream);
		KeyTable::Serialize(Shot, stream);
		KeyTable::Serialize(Debris, stream);
		stream.Serialize(BlastAnimWait);
	}
}


bool WarheadTypeClass::Is_EM_Pulse(void) const
{
	return(IsEMEffect && EMPDuration == 0 && Rule->IsEMEffectPulse);
}


bool WarheadTypeClass::Reaches_At_Zero_Damage(void) const
{
	return(IsWebby || IsAllowZeroDamage || AttachEffect.Is_Defined() || EMPDuration != 0);
}


bool WarheadTypeClass::Is_Death_Weapon_Suppressed(TechnoTypeClass const * type) const
{
	RTTIType const kind = type->Fetch_RTTI();
	if ((kind == RTTI_UNITTYPE && IsDeathWeaponSuppressVehicles) || (kind == RTTI_INFANTRYTYPE && IsDeathWeaponSuppressInfantry)) {
		return(true);
	}
	return(DeathWeaponSuppress.Is_In_List(const_cast<TechnoTypeClass *>(type)));
}


/// <summary>
/// Fetches the warhead of the name specified, creating it if it does not exist yet.
/// Use this routine while processing the rules so that a warhead mentioned before its own
/// section has been read will still resolve to a real object.
/// </summary>
/// <param name="name">The INI name of the warhead desired.</param>
/// <returns>Returns with a pointer to the warhead type of that name.</returns>
WarheadTypeClass * WarheadTypeClass::Find_Or_Make(const char * name)
{
	return(TFind_Or_Make<WarheadTypeClass>(name, Warheads));
}


/// <summary>
/// Removes any reference this warhead holds to the specified object.
/// This routine is called when an object is about to be destroyed so that the warhead
/// will not be left pointing at it.
/// </summary>
void WarheadTypeClass::Detach(AbstractClass const * target, bool all)
{
	if (target == (AbstractClass *)Particle) {
		Particle = NULL;
	}
	ExplosionSet.Delete((AnimTypeClass *)target);
	KeyTable::Detach(Keys, target);
	KeyTable::Detach(Effects, target);
	KeyTable::Detach(Kills, target);
	KeyTable::Detach(Blast, target);
	KeyTable::Detach(Hold, target);
	KeyTable::Detach(Shot, target);
	if (target == (AbstractClass *)EMPSparkles) {
		EMPSparkles = NULL;
	}
	DebrisTypes.Delete((VoxelAnimTypeClass const *)target);
	if (target == (AbstractClass *)AttachEffect.Animation) {
		AttachEffect.Animation = NULL;
	}
}


/// <summary>
/// Finds the warhead type that goes by the name specified.
/// This routine is used when resolving a warhead reference in the rules database.
/// </summary>
/// <param name="name">The INI name of the warhead to search for.</param>
/// <returns>Returns with a pointer to the warhead type. Otherwise, NULL is returned.</returns>
WarheadTypeClass *WarheadTypeClass::From_Name(char const * name)
{
	for (int index = 0; index < Warheads.Count(); index++) {
		if (stricmp(Warheads[index]->Name(), name) == 0) {
			return(Warheads[index]);
		}
	}
	return(NULL);
}


/// <summary>
/// Fetches the RTTI type of this object.
/// </summary>
/// <returns>Returns with the RTTI identifier that marks this object as a warhead type.</returns>
RTTIType WarheadTypeClass::Fetch_RTTI(void) const
{
	return(RTTI_WARHEADTYPE);
}
