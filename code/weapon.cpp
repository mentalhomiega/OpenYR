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

/* $Header: /CounterStrike/WEAPON.CPP 1     3/03/97 10:26a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : WEAPON.CPP                                                   *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : 05/20/96                                                     *
 *                                                                                             *
 *                  Last Update : September 9, 1996 [JLB]                                      *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   Armor_From_Name -- Convert ASCII name into armor type number.                             *
 *   WeaponTypeClass::As_Pointer -- Give a weapon type ID, fetch pointer to weapon type object.*
 *   WeaponTypeClass::Read_INI -- Fetch the weapon data from the INI database.                 *
 *   WeaponTypeClass::WeaponTypeClass -- Default constructor for weapon type objects.          *
 *   WeaponTypeClass::operator delete -- Returns weapon type object back to special heap.      *
 *   WeaponTypeClass::operator new -- Allocates a weapon type object form the special heap.    *
 *   WeaponTypeClass::~WeaponTypeClass -- Destructor for weapon type class objects.            *
 *   Weapon_From_Name -- Conver ASCII name to weapon type ID number.                           *
 *   WeaponTypeClass::Allowed_Threats -- Determine what threats this weapon can address.       *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "armortypes.h"
#include "weapon.h"

#include "_rules.h"
#include "_weapon.h"
#include "animtype.h"
#include "bullettype.h"
#include "combat.h"
#include "dbgprint.h"
#include "computerai.h"
#include "findmake.h"
#include "globals.h"
#include "incdec.h"
#include "psystype.h"
#include "rules.h"
#include "savestream.h"
#include "sun.h"
#include "swizzle.h"
#include "techno.h"
#include "tracker.h"
#include "emissive.h"
#include "objectkeyrules.h"
#include "phoboseffect.h"
#include "phobostarget.h"
#include "rtti.hh"
#include "warhead.h"

#include <algorithm>
#include <cstring>
#include <set>
#include <string>


/***********************************************************************************************
 * WeaponTypeClass::WeaponTypeClass -- Default constructor for weapon type objects.            *
 *                                                                                             *
 *    This default constructor will initialize all the values of the weapon to the default     *
 *    state. Thus, if any of these settings are not specifically overridden by the rules.ini   *
 *    file, they will remain this value in the game.                                           *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/17/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
WeaponTypeClass::WeaponTypeClass(char const * ininame) :
	BASECLASS(ininame),
	IsSupressed(false),
	IsCamera(false),
	IsInfiniteMindControl(false),
	IsFireInTransport(true),
	IsFireWhileMoving(true),
	IsRadBeam(false),
	IsRadEruption(false),
	RadLevel(0),
	IsLimboLaunch(false),
	IsFireOnce(false),
	IsAbductor(false),
	AbductBelowPercent(1.0),
	AbductAnim(NULL),
	IsAbductChangeOwner(false),
	AbductMaxHealth(0),
	IsAbductTemporal(false),
	HasIvanDelay(false),
	IvanDelay(0),
	IvanWarhead(NULL),
	HasIvanDamage(false),
	IvanDamage(0),
	IvanAttachSound(IVAN_SOUND_UNSET),
	IvanTickingSound(IVAN_SOUND_UNSET),
	IvanImage(),
	IvanDetachable(-1),
	IvanDetonateOnSell(-1),
	IvanDestroysBridges(-1),
	IvanCanDetonateTimeBomb(-1),
	IsIvanDeathBomb(false),
	IsIvanDeathBombOnAllies(false),
	IvanCanDetonateDeathBomb(-1),
	IvanFlickerRate(-1),
	IvanImageData(NULL),
	IvanImageLooked(false),
	OpenToppedAnim(NULL),
	OccupantAnim(NULL),
	AssaultAnim(NULL),
	IsElectric(false),
	IsLaser(false),
	IsMigAttackCursor(false),
	IsSabotageCursor(false),
	IsElectricBolt(false),
	EmissiveStrength(0),
	IsSpawner(false),
	IsSuicide(false),
	IsDiskLaser(false),
	IsDrainWeapon(false),
	IsAlternateColor(false),
	IsIonSensitive(false),
	Burst(1),
	StrafingShots(5),
	BurstDelays(),
	CanTarget(PhobosRules::TARGET_ALL),
	CanTargetHouses(PhobosRules::HOUSE_ALL),
	IsSingleColor(false),
	AreaFireTarget(PhobosRules::AREA_FIRE_BASE),
	AmmoUse(1),
	Bullet(NULL),
	Attack(0),
	MaxSpeed(MPH_IMMOBILE),
	WarheadPtr(NULL),
	ROF(0),
	Range(0),
	AmbientDamage(0),
	ProjectileRange(100000),
	MinimumRange(0),
	AttachedParticleSystem(NULL),
	LaserInnerColor(0, 0, 0),
	LaserOuterColor(0, 0, 0),
	LaserOuterSpread(0, 0, 0),
	UseFireParticles(false),
	UseSparkParticles(false),
	IsRailgun(false),
	IsDetachedRailgun(false),
	BoltColorMask(0),
	HasBoltParticleSystem(false),
	BoltParticleSystem(NULL),
	HasBeamColor(false),
	IsBeamHouseColor(false),
	BeamDuration(-1),
	BeamAmplitude(-1.0),
	LaserThickness(1),
	HasWaveColor(false),
	WaveColor{},
	HasWaveIntensity(false),
	WaveIntensity{},
	IsWaveHouseColor(false),
	IsWaveLaser(false),
	IsWaveBigLaser(false),
	WaveReverseVehicles(-1),
	WaveReverseBuildings(-1),
	WaveReverseInfantry(-1),
	WaveReverseAircraft(-1),
	WaveReverseOthers(-1),
	IsLobber(false),
	IsBright(false),
	LaserDuration(10),
	IsBigLaser(false),
	IsSonic(false),
	ApplyDamage(-1),
	IsMagBeam(false),
	IsDecloakToFire(true),
	IsAreaFire(false),
	IsNeverUse(false),
	IsCellRangefinding(false),
	IsOmniFire(false),
	IsDistributedFire(false),
	IsRevealOnFire(true),
	IsTerrainFire(false),
	DisguiseFakeBlinkTime(0),
	IsHouseColor(false),
	IsTurboBoosted(false),
	Sound(),
	Anim(),
	IsExtendedAnimFacings(false)
{

	Create_ID();
	Weapons.Add(this);
}


/***********************************************************************************************
 * WeaponTypeClass::~WeaponTypeClass -- Destructor for weapon type class objects.              *
 *                                                                                             *
 *    This destructor really doesn't do anything but set the pointers to NULL. This is a       *
 *    general purposes safety tactic but is otherwise useless.                                 *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/17/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
WeaponTypeClass::~WeaponTypeClass(void)
{
	Detach_This_From_All(this, true);
	Bullet = NULL;
	WarheadPtr = NULL;

	Weapons.Delete(this);
}


/***********************************************************************************************
 * WeaponTypeClass::Read_INI -- Fetch the weapon data from the INI database.                   *
 *                                                                                             *
 *    This routine will fetch the weapon data for this weapon type object from the INI         *
 *    database specified.                                                                      *
 *                                                                                             *
 * INPUT:   ini   -- Reference to the INI database that the weapon data will be fetched        *
 *                   from.                                                                     *
 *                                                                                             *
 * OUTPUT:  bool; Was this weapon type described in the database and the values retrieved?     *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/19/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool WeaponTypeClass::Read_INI(CCINIClass const & ini)
{
	bool const has_section = ini.Is_Present(IniName);
	if (has_section) {
		AmbientDamage = ini.Get_Int(IniName, "AmbientDamage", AmbientDamage);
		IsSonic = ini.Get_Bool(IniName, "IsSonic", IsSonic);
		Keys.Read_INI(ini, IniName);
		if (ini.Is_Present(IniName, "ApplyDamage")) {
			ApplyDamage = ini.Get_Bool(IniName, "ApplyDamage", false) ? 1 : 0;
		}
		IsMagBeam = ini.Get_Bool(IniName, "IsMagBeam", IsMagBeam);
		IsDecloakToFire = ini.Get_Bool(IniName, "DecloakToFire", IsDecloakToFire);
		IsAreaFire = ini.Get_Bool(IniName, "AreaFire", IsAreaFire);
		IsNeverUse = ini.Get_Bool(IniName, "NeverUse", IsNeverUse);
		IsCellRangefinding = ini.Get_Bool(IniName, "CellRangefinding", IsCellRangefinding);
		IsOmniFire = ini.Get_Bool(IniName, "OmniFire", IsOmniFire);
		IsDistributedFire = ini.Get_Bool(IniName, "DistributedWeaponFire", IsDistributedFire);
		IsRevealOnFire = ini.Get_Bool(IniName, "RevealOnFire", IsRevealOnFire);
		IsTerrainFire = ini.Get_Bool(IniName, "TerrainFire", IsTerrainFire);
		DisguiseFakeBlinkTime = ini.Get_Int(IniName, "DisguiseFakeBlinkTime", DisguiseFakeBlinkTime);
		IsHouseColor = ini.Get_Bool(IniName, "IsHouseColor", IsHouseColor);
		IsSupressed = ini.Get_Bool(IniName, "Supress", IsSupressed);
		Burst = ini.Get_Int(IniName, "Burst", Burst);
		if (Burst < 1) {
			Burst = 1;
		}
		StrafingShots = std::max(1, ini.Get_Int(IniName, "Strafing.Shots", StrafingShots));
		BurstDelays = ini.Get_IntList(IniName, "Burst.Delays", BurstDelays);
		CanTarget = Get_Affected_Targets(ini, IniName, "CanTarget", CanTarget);
		CanTargetHouses = Get_Affected_Houses(ini, IniName, "CanTargetHouses", CanTargetHouses);
		IsSingleColor = ini.Get_Bool(IniName, "IsSingleColor", IsSingleColor);
		AreaFireTarget = Get_Area_Fire_Target(ini, IniName, "AreaFire.Target", AreaFireTarget);
		Read_Extra_Warheads_INI(ini);
		Read_Effect_Attach_INI(ini);
		Read_Effect_Requirement_INI(ini);
		AmmoUse = std::max(ini.Get_Int(IniName, "Ammo", AmmoUse), 0);
		Attack = ini.Get_Int(IniName, "Damage", Attack);
		MaxSpeed = ini.Get_MPHType(IniName, "Speed", MaxSpeed);
		ROF = ini.Get_Int(IniName, "ROF", ROF);
		Range = ini.Get_Lepton(IniName, "Range", Range);
		ProjectileRange = ini.Get_Lepton(IniName, "ProjectileRange", ProjectileRange);

		MinimumRange = ini.Get_Lepton(IniName, "MinimumRange", MinimumRange);

		Sound = ini.Get_VocType_List(ini, IniName, "Report", Sound);
		Anim = TGet_TypeList<AnimTypeClass>(ini, IniName, "Anim", Anim);
		IsExtendedAnimFacings = ini.Get_Bool(IniName, "ExtendedAnimFacings", IsExtendedAnimFacings);

		IsCamera = ini.Get_Bool(IniName, "Camera", IsCamera);
		IsInfiniteMindControl = ini.Get_Bool(IniName, "InfiniteMindControl", IsInfiniteMindControl);
		IsFireInTransport = ini.Get_Bool(IniName, "FireInTransport", IsFireInTransport);
		IsFireWhileMoving = ini.Get_Bool(IniName, "FireWhileMoving", IsFireWhileMoving);
		IsRadBeam = ini.Get_Bool(IniName, "IsRadBeam", IsRadBeam);
		IsRadEruption = ini.Get_Bool(IniName, "IsRadEruption", IsRadEruption);
		RadLevel = ini.Get_Int(IniName, "RadLevel", RadLevel);
		IsLimboLaunch = ini.Get_Bool(IniName, "LimboLaunch", IsLimboLaunch);
		IsFireOnce = ini.Get_Bool(IniName, "FireOnce", IsFireOnce);
		IsAbductor = ini.Get_Bool(IniName, "Abductor", IsAbductor);
		AbductBelowPercent = ini.Get_Float(IniName, "Abductor.AbductBelowPercent", AbductBelowPercent);
		AbductAnim = TGet_Class(ini, IniName, "Abductor.Anim", AbductAnim);
		IsAbductChangeOwner = ini.Get_Bool(IniName, "Abductor.ChangeOwner", IsAbductChangeOwner);
		AbductMaxHealth = ini.Get_Int(IniName, "Abductor.MaxHealth", AbductMaxHealth);
		IsAbductTemporal = ini.Get_Bool(IniName, "Abductor.Temporal", IsAbductTemporal);
		if (ini.Is_Present(IniName, "IvanBomb.Delay")) {
			IvanDelay = ini.Get_Int(IniName, "IvanBomb.Delay", IvanDelay);
			HasIvanDelay = true;
		}
		IvanWarhead = TGet_Class(ini, IniName, "IvanBomb.Warhead", IvanWarhead);
		if (ini.Is_Present(IniName, "IvanBomb.Damage")) {
			IvanDamage = ini.Get_Int(IniName, "IvanBomb.Damage", IvanDamage);
			HasIvanDamage = true;
		}
		if (ini.Is_Present(IniName, "IvanBomb.AttachSound")) {
			IvanAttachSound = ini.Get_VocType(IniName, "IvanBomb.AttachSound", VOC_NONE);
		}
		if (ini.Is_Present(IniName, "IvanBomb.TickingSound")) {
			IvanTickingSound = ini.Get_VocType(IniName, "IvanBomb.TickingSound", VOC_NONE);
		}
		if (ini.Is_Present(IniName, "IvanBomb.Image")) {
			IvanImage = ini.Get_String(IniName, "IvanBomb.Image", "");
			IvanImageData = NULL;
			IvanImageLooked = false;
		}
		IvanFlickerRate = ini.Get_Int(IniName, "IvanBomb.FlickerRate", IvanFlickerRate);
		if (ini.Is_Present(IniName, "IvanBomb.Detachable")) {
			IvanDetachable = ini.Get_Bool(IniName, "IvanBomb.Detachable", true) ? 1 : 0;
		}
		if (ini.Is_Present(IniName, "IvanBomb.DetonateOnSell")) {
			IvanDetonateOnSell = ini.Get_Bool(IniName, "IvanBomb.DetonateOnSell", true) ? 1 : 0;
		}
		if (ini.Is_Present(IniName, "IvanBomb.DestroysBridges")) {
			IvanDestroysBridges = ini.Get_Bool(IniName, "IvanBomb.DestroysBridges", true) ? 1 : 0;
		}
		if (ini.Is_Present(IniName, "IvanBomb.CanDetonateTimeBomb")) {
			IvanCanDetonateTimeBomb = ini.Get_Bool(IniName, "IvanBomb.CanDetonateTimeBomb", false) ? 1 : 0;
		}
		IsIvanDeathBomb = ini.Get_Bool(IniName, "IvanBomb.DeathBomb", IsIvanDeathBomb);
		IsIvanDeathBombOnAllies = ini.Get_Bool(IniName, "IvanBomb.DeathBombOnAllies", IsIvanDeathBombOnAllies);
		if (ini.Is_Present(IniName, "IvanBomb.CanDetonateDeathBomb")) {
			IvanCanDetonateDeathBomb = ini.Get_Bool(IniName, "IvanBomb.CanDetonateDeathBomb", false) ? 1 : 0;
		}
		OpenToppedAnim = TGet_Class(ini, IniName, "OpenToppedAnim", OpenToppedAnim);
		OccupantAnim = TGet_Class(ini, IniName, "OccupantAnim", OccupantAnim);
		AssaultAnim = TGet_Class(ini, IniName, "AssaultAnim", AssaultAnim);
		IsLaser = ini.Get_Bool(IniName, "IsLaser", IsLaser);
		IsMigAttackCursor = ini.Get_Bool(IniName, "MigAttackCursor", IsMigAttackCursor);
		IsSabotageCursor = ini.Get_Bool(IniName, "SabotageCursor", IsSabotageCursor);
		IsElectricBolt = ini.Get_Bool(IniName, "IsElectricBolt", IsElectricBolt);
		EmissiveStrength = Emissive_Parse_Strength(ini.Get_String(IniName, "Emissive", "").c_str(), IsLaser ? EmissiveDefaults[EMISSIVE_LASER].Strength : (IsElectricBolt ? EmissiveDefaults[EMISSIVE_ELECTRIC_BOLT].Strength : 0));
		IsSpawner = ini.Get_Bool(IniName, "Spawner", IsSpawner);
		IsSuicide = ini.Get_Bool(IniName, "Suicide", IsSuicide);
		IsDiskLaser = ini.Get_Bool(IniName, "DiskLaser", IsDiskLaser);
		IsDrainWeapon = ini.Get_Bool(IniName, "DrainWeapon", IsDrainWeapon);
		IsAlternateColor = ini.Get_Bool(IniName, "IsAlternateColor", IsAlternateColor);
		IsElectric = ini.Get_Bool(IniName, "Charges", IsElectric);
		IsTurboBoosted = ini.Get_Bool(IniName, "TurboBoost", IsTurboBoosted);

		UseFireParticles = ini.Get_Bool(IniName, "UseFireParticles", UseFireParticles);
		UseSparkParticles = ini.Get_Bool(IniName, "UseSparkParticles", UseSparkParticles);
		IsRailgun = ini.Get_Bool(IniName, "IsRailgun", IsRailgun);
		IsDetachedRailgun = ini.Get_Bool(IniName, "IsDetachedRailgun", IsDetachedRailgun);
		if (ini.Is_Present(IniName, "Bolt.Color1")) {
			BoltColor[0] = ini.Get_RGBClass(IniName, "Bolt.Color1", BoltColor[0]);
			BoltColorMask |= 1;
		}
		if (ini.Is_Present(IniName, "Bolt.Color2")) {
			BoltColor[1] = ini.Get_RGBClass(IniName, "Bolt.Color2", BoltColor[1]);
			BoltColorMask |= 2;
		}
		if (ini.Is_Present(IniName, "Bolt.Color3")) {
			BoltColor[2] = ini.Get_RGBClass(IniName, "Bolt.Color3", BoltColor[2]);
			BoltColorMask |= 4;
		}
		if (ini.Is_Present(IniName, "Bolt.ParticleSystem")) {
			char sparks[64] = "";
			ini.Get_String(IniName, "Bolt.ParticleSystem", "", sparks, sizeof(sparks));
			// "none" starts no system, where From_Name would make a type of that name.
			ParticleSystemType const system = stricmp(sparks, "none") == 0 ? PARTSYS_NONE : ParticleSystemTypeClass::From_Name(sparks);
			BoltParticleSystem = (system != PARTSYS_NONE) ? ParticleSystemTypes[system] : NULL;
			HasBoltParticleSystem = true;
		}
		if (ini.Is_Present(IniName, "Beam.Color")) {
			BeamColor = ini.Get_RGBClass(IniName, "Beam.Color", BeamColor);
			HasBeamColor = true;
		}
		IsBeamHouseColor = ini.Get_Bool(IniName, "Beam.IsHouseColor", IsBeamHouseColor);
		IsLobber = ini.Get_Bool(IniName, "Lobber", IsLobber);

		LaserInnerColor = ini.Get_RGBClass(IniName, "LaserInnerColor", LaserInnerColor);
		LaserOuterColor = ini.Get_RGBClass(IniName, "LaserOuterColor", LaserOuterColor);
		LaserOuterSpread = ini.Get_RGBClass(IniName, "LaserOuterSpread", LaserOuterSpread);
		LaserDuration = ini.Get_Int(IniName, "LaserDuration", LaserDuration);
		IsBigLaser = ini.Get_Bool(IniName, "IsBigLaser", IsBigLaser);
		IsWaveBigLaser = ini.Get_Bool(IniName, "Wave.IsBigLaser", IsWaveBigLaser);
		if (ini.Is_Present(IniName, "Wave.IsBigLaser")) {
			IsBigLaser = IsWaveBigLaser;
		}
		IsWaveLaser = ini.Get_Bool(IniName, "Wave.IsLaser", IsWaveLaser);
		LaserThickness = std::max(1, ini.Get_Int(IniName, "LaserThickness", LaserThickness));
		BeamDuration = ini.Get_Int(IniName, "Beam.Duration", BeamDuration);
		BeamAmplitude = ini.Get_Float(IniName, "Beam.Amplitude", BeamAmplitude);
		if (ini.Is_Present(IniName, "Wave.Color")) {
			HasWaveColor = ObjectKeyRules::Parse_Triplet(ini.Get_String(IniName, "Wave.Color"), WaveColor);
		}
		if (ini.Is_Present(IniName, "Wave.Intensity")) {
			HasWaveIntensity = ObjectKeyRules::Parse_Triplet(ini.Get_String(IniName, "Wave.Intensity"), WaveIntensity);
		}
		IsWaveHouseColor = ini.Get_Bool(IniName, "Wave.IsHouseColor", IsWaveHouseColor);
		if (ini.Is_Present(IniName, "Wave.ReverseAgainstVehicles")) WaveReverseVehicles = ini.Get_Bool(IniName, "Wave.ReverseAgainstVehicles", false) ? 1 : 0;
		if (ini.Is_Present(IniName, "Wave.ReverseAgainstBuildings")) WaveReverseBuildings = ini.Get_Bool(IniName, "Wave.ReverseAgainstBuildings", false) ? 1 : 0;
		if (ini.Is_Present(IniName, "Wave.ReverseAgainstInfantry")) WaveReverseInfantry = ini.Get_Bool(IniName, "Wave.ReverseAgainstInfantry", false) ? 1 : 0;
		if (ini.Is_Present(IniName, "Wave.ReverseAgainstAircraft")) WaveReverseAircraft = ini.Get_Bool(IniName, "Wave.ReverseAgainstAircraft", false) ? 1 : 0;
		if (ini.Is_Present(IniName, "Wave.ReverseAgainstOthers")) WaveReverseOthers = ini.Get_Bool(IniName, "Wave.ReverseAgainstOthers", false) ? 1 : 0;
		if (ini.Is_Present(IniName, "Cursor.Attack")) CursorAttack = ini.Get_String(IniName, "Cursor.Attack");
		if (ini.Is_Present(IniName, "Cursor.AttackOutOfRange")) CursorAttackOutOfRange = ini.Get_String(IniName, "Cursor.AttackOutOfRange");

		IsBright = ini.Get_Bool(IniName, "Bright", IsBright);
		IsIonSensitive = ini.Get_Bool(IniName, "IonSensitive", IsIonSensitive);

		char buffer[20];
		buffer[0] = '\0';
		ini.Get_String(IniName, "AttachedParticleSystem", buffer, buffer, sizeof(buffer));
		ParticleSystemType ps = ParticleSystemTypeClass::From_Name(buffer);
		if (ps != PARTSYS_NONE) {
			AttachedParticleSystem = ParticleSystemTypes[ps];
		}

		WarheadPtr = TGet_Class(ini, IniName, "Warhead", WarheadPtr);
		Bullet = TGet_Class(ini, IniName, "Projectile", Bullet);
	}

	Ensure_Defaults();
	return(has_section);
}


/// <summary>
/// Gives a weapon with no projectile or warhead the default ones, so that it can fire.
/// A pointer that is already set stays as it is, and each weapon name is logged once per run.
/// </summary>
/// <remarks>Read_INI calls this for each weapon it reads. RulesClass::Addition calls it for every
/// weapon when the rules pass ends, which covers the weapons no Read_INI pass reached.</remarks>
void WeaponTypeClass::Ensure_Defaults(void)
{
	// gamemd crashes on a NULL projectile instead (its range test reads the projectile unchecked).
	bool const no_projectile = Bullet == NULL;
	bool const no_warhead = WarheadPtr == NULL;
	if (no_projectile || no_warhead) {
		// Each rules layer reads every weapon again, so each weapon is logged once per run.
		static std::set<std::string> logged;
		if (logged.insert(Name()).second) {
			if (no_projectile && no_warhead) {
				DebugString("[%s] has no projectile or warhead; it uses the default projectile and warhead.\n", Name());
			} else if (no_projectile) {
				DebugString("[%s] has no projectile (no section, or Projectile= names none); it uses the default projectile.\n", Name());
			} else {
				DebugString("[%s] has no warhead (no section, or Warhead= names none); it uses the default warhead.\n", Name());
			}
		}
		if (no_projectile) {
			Bullet = BulletTypeClass::Find_Or_Make("<missing>");
		}
		if (no_warhead) {
			WarheadPtr = WarheadTypeClass::Find_Or_Make("<missing>");
		}
	}
}


/// <summary>
/// Sets the launch speed for a ballistic weapon.
/// A weapon that throws an unguided projectile must launch it hard enough to carry it the
/// weapon's full range, so the speed is worked out from that range and the gravity the
/// projectile falls under. A guided projectile steers itself and is left alone.
/// </summary>
/// <remarks>Only call this routine once the rules have been read, since it leans on them.</remarks>
void WeaponTypeClass::Init_Max_Speed(void)
{
	if (Bullet != NULL && Bullet->ROT == 0) {
		MaxSpeed = Calculate_Projectile_Speed(Range, Bullet->Pull());
	}
}


/***********************************************************************************************
 * Armor_From_Name -- Convert ASCII name into armor type number.                               *
 *                                                                                             *
 *    This will find the armor type that matches the ASCII name specified and then will return *
 *    the armor ID number of it.                                                               *
 *                                                                                             *
 * INPUT:   name  -- Pointer to the ASCII name of the armor to find.                           *
 *                                                                                             *
 * OUTPUT:  Returns with the armor ID number of the armor that matches the name specified. If  *
 *          no match could be found, then ARMOR_NONE is returned.                              *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/17/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
ArmorType Armor_From_Name(char const * name)
{
	ArmorType armor = ARMOR_NONE;
	if (name != NULL) {
		Find_Armor_Type(name, armor);
	}
	return(armor);
}


/***********************************************************************************************
 * WeaponTypeClass::Allowed_Threats -- Determine what threats this weapon can address.         *
 *                                                                                             *
 *    This routine will examine the capabilities of this weapon and return with the threat     *
 *    types that it can address.                                                               *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the threat types that this weapon can address.                        *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/09/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
ThreatType WeaponTypeClass::Allowed_Threats(void) const
{
	if (Bullet->IsAntiVehicle) {
		return(THREAT_VEHICLES);
	}
	ThreatType threat = THREAT_NORMAL;
	if (Bullet->IsAntiAircraft) {
		threat = ThreatType(threat | THREAT_AIR);
	}
	if (Bullet->IsAntiGround) {
		threat = ThreatType(threat | THREAT_INFANTRY|THREAT_VEHICLES|THREAT_BOATS|THREAT_BUILDINGS);
	}
	return(threat);
}


/// <summary>
/// Can this weapon knock down a wall?
/// The answer comes from the warhead the weapon fires, and it is used when deciding whether
/// an object should bother attacking a wall that is in its way.
/// </summary>
/// <returns>bool; Will this weapon destroy walls?</returns>
bool WeaponTypeClass::Is_Wall_Destroyer(void) const
{
	if (WarheadPtr != NULL && WarheadPtr->IsWallDestroyer) {
		return(true);
	}
	return(false);
}


/// <summary>
/// Tells whether a shot from this weapon picks its Anim entry by the direction it fires in.
/// </summary>
/// <remarks>Only an eight-entry list does so, plus 16, 32 and 64 when IsExtendedAnimFacings is set.
/// Any other list plays entry 0 on every shot.</remarks>
/// <returns>bool; Does the entry depend on the firing direction?</returns>
bool WeaponTypeClass::Anim_Picks_By_Facing(void) const
{
	int const count = Anim.Count();
	return(count == 8 || (IsExtendedAnimFacings && (count == 16 || count == 32 || count == 64)));
}


/// <summary>
/// Adds this weapon type's data to the CRC calculation.
/// This routine is used by the multiplayer sync checker to prove that every machine agrees
/// about the weapon, so the projectile and warhead it refers to are submitted by identifier
/// rather than by pointer.
/// </summary>
/// <param name="crc">The checksum engine to submit the data to.</param>
void WeaponTypeClass::Compute_CRC(CRCEngine &crc) const
{
	BASECLASS::Compute_CRC(crc);
	crc(AmbientDamage);
	crc(IsSonic);
	crc(ApplyDamage);
	crc(IsCellRangefinding);
	crc(IsOmniFire);
	crc(IsRevealOnFire);
	crc(IsTerrainFire);
	crc(DisguiseFakeBlinkTime);
	crc(IsFireWhileMoving);
	if (AssaultAnim != NULL) crc(AssaultAnim->Fetch_ID());
	crc(IsHouseColor);
	crc(IsTurboBoosted);
	crc(IsSupressed);
	crc(IsCamera);
	crc(IsInfiniteMindControl);
	crc(IsFireInTransport);
	crc(IsRadBeam);
	crc(IsRadEruption);
	crc(RadLevel);
	crc(IsLimboLaunch);
	crc(IsFireOnce);
	crc(IsLaser);
	crc(IsMigAttackCursor);
	crc(IsSabotageCursor);
	crc(IsElectricBolt);
	crc(IsAlternateColor);
	crc(Burst);
	crc(AmmoUse);
	if (Bullet != NULL) crc(Bullet->Fetch_ID());
	crc(Attack);
	crc(MaxSpeed);
	if (WarheadPtr != NULL) crc(WarheadPtr->Fetch_ID());
	crc(ROF);
	crc(Range);
	crc(Sound.Count());
	crc(Anim.Count());
	crc(UseFireParticles);
	crc(IsLobber);
	crc((char)LaserDuration);
	crc(IsBigLaser);
	crc(IsRailgun);
	crc(IsDetachedRailgun);
	crc(IsElectric);
	crc(IsBright);
	crc(UseSparkParticles);
	Keys.Compute_CRC(crc);
}


ClassID WeaponTypeClass::Class_ID(void) const
{
	return(ClassID_WeaponTypeClass);
}


/// <summary>
/// Lists the members this weapon type carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void WeaponTypeClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	stream.Serialize(AmbientDamage);
	stream.Serialize(Burst);
	stream.Serialize(StrafingShots);
	stream.Serialize(BurstDelays);
	stream.Serialize(CanTarget);
	stream.Serialize(CanTargetHouses);
	stream.Serialize(IsSingleColor);
	stream.Serialize(AreaFireTarget);
	stream.Serialize(ExtraWarheads);
	stream.Serialize(ExtraWarheadsDamageOverrides);
	stream.Serialize(ExtraWarheadsDetonationChances);
	stream.Serialize(ExtraWarheadsFullDetonation);
	stream.Serialize(ExtraWarheadsRollChances);
	stream.Serialize(ExtraWarheadsRandomWeights);
	stream.Serialize(EffectAttach);
	stream.Serialize(EffectRequire);
	stream.Serialize(AmmoUse);
	stream.Serialize(Bullet);
	stream.Serialize(Attack);
	stream.Serialize(MaxSpeed);
	stream.Serialize(WarheadPtr);
	stream.Serialize(ROF);
	stream.Serialize(Range);
	stream.Serialize(ProjectileRange);
	stream.Serialize(MinimumRange);
	stream.Serialize(Sound);
	stream.Serialize(Anim);
	stream.Serialize(IsExtendedAnimFacings);
	stream.Serialize(AttachedParticleSystem);
	stream.Serialize(LaserInnerColor);
	stream.Serialize(LaserOuterColor);
	stream.Serialize(LaserOuterSpread);
	stream.Serialize(UseFireParticles);
	stream.Serialize(UseSparkParticles);
	stream.Serialize(IsRailgun);
	stream.Serialize(IsLobber);
	stream.Serialize(IsBright);
	stream.Serialize(LaserDuration);
	stream.Serialize(IsBigLaser);
	stream.Serialize(IsSonic);
	stream.Serialize(ApplyDamage);
	stream.Serialize(IsMagBeam);
	stream.Serialize(IsDecloakToFire);
	stream.Serialize(IsAreaFire);
	stream.Serialize(IsNeverUse);
	stream.Serialize(IsCellRangefinding);
	stream.Serialize(IsOmniFire);
	stream.Serialize(IsDistributedFire);
	stream.Serialize(IsRevealOnFire);
	stream.Serialize(IsTerrainFire);
	stream.Serialize(DisguiseFakeBlinkTime);
	stream.Serialize(IsFireWhileMoving);
	stream.Serialize(IsHouseColor);
	stream.Serialize(IsTurboBoosted);
	stream.Serialize(IsSupressed);
	stream.Serialize(IsCamera);
	stream.Serialize(IsInfiniteMindControl);
	stream.Serialize(IsFireInTransport);
	stream.Serialize(IsRadBeam);
	stream.Serialize(IsRadEruption);
	stream.Serialize(RadLevel);
	stream.Serialize(IsLimboLaunch);
	stream.Serialize(IsFireOnce);
	stream.Serialize(OpenToppedAnim);
	stream.Serialize(OccupantAnim);
	stream.Serialize(AssaultAnim);
	stream.Serialize(IsElectric);
	stream.Serialize(IsLaser);
	stream.Serialize(IsMigAttackCursor);
	stream.Serialize(IsSabotageCursor);
	stream.Serialize(IsElectricBolt);
	stream.Serialize(IsSpawner);
	stream.Serialize(IsSuicide);
	stream.Serialize(IsDiskLaser);
	stream.Serialize(IsDrainWeapon);
	stream.Serialize(IsAlternateColor);
	stream.Serialize(IsIonSensitive);
	stream.Serialize(IsAbductor);
	stream.Serialize(AbductBelowPercent);
	stream.Serialize(AbductAnim);
	stream.Serialize(IsAbductChangeOwner);
	stream.Serialize(AbductMaxHealth);
	stream.Serialize(IsAbductTemporal);
	stream.Serialize(HasIvanDelay);
	stream.Serialize(IvanDelay);
	stream.Serialize(IvanWarhead);
	stream.Serialize(HasIvanDamage);
	stream.Serialize(IvanDamage);
	stream.Serialize(IvanAttachSound);
	stream.Serialize(IvanTickingSound);
	stream.Serialize(IvanDetachable);
	stream.Serialize(IvanDetonateOnSell);
	stream.Serialize(IvanDestroysBridges);
	stream.Serialize(IvanCanDetonateTimeBomb);
	stream.Serialize(IsIvanDeathBomb);
	stream.Serialize(IsIvanDeathBombOnAllies);
	stream.Serialize(IvanCanDetonateDeathBomb);
	stream.Serialize(IvanFlickerRate);
	stream.Serialize(IsDetachedRailgun);
	stream.Serialize(BoltColorMask);
	stream.Serialize(BoltColor[0]);
	stream.Serialize(BoltColor[1]);
	stream.Serialize(BoltColor[2]);
	stream.Serialize(HasBoltParticleSystem);
	stream.Serialize(BoltParticleSystem);
	stream.Serialize(HasBeamColor);
	stream.Serialize(BeamColor);
	stream.Serialize(IsBeamHouseColor);
	stream.Serialize(BeamDuration);
	stream.Serialize(BeamAmplitude);
	stream.Serialize(LaserThickness);
	stream.Serialize(HasWaveColor);
	stream.Serialize(WaveColor);
	stream.Serialize(IsWaveHouseColor);
	stream.Serialize(IsWaveLaser);
	stream.Serialize(IsWaveBigLaser);
	stream.Serialize(HasWaveIntensity);
	stream.Serialize(WaveIntensity);
	stream.Serialize(WaveReverseVehicles);
	stream.Serialize(WaveReverseBuildings);
	stream.Serialize(WaveReverseInfantry);
	stream.Serialize(WaveReverseAircraft);
	stream.Serialize(WaveReverseOthers);
	stream.Serialize(CursorAttack);
	stream.Serialize(CursorAttackOutOfRange);
	stream.Serialize(IvanImage);
	stream.Serialize(EmissiveStrength);
	if (stream.Revision() >= PHOBOS_KEYS_REVISION) {
		Keys.Serialize(stream);
	}
	// IvanImageData -- found again from IvanImage the first time a bomb of this weapon is drawn.
	// IvanImageLooked
}


// gamemd's wave sizes make its second wave kind (WAVE_BIG_LASER) the wider band, which the Ares page gives to Wave.IsLaser.
WaveType WeaponTypeClass::Laser_Wave(void) const
{
	if (IsWaveLaser) {
		return(WAVE_BIG_LASER);
	}
	return(IsWaveBigLaser ? WAVE_LASER : WAVE_NONE);
}


/// <summary>
/// Is a wave this weapon draws between the firer and a target of this kind drawn from the target back to the firer? A
/// weapon that sets no Wave.ReverseAgainst key for the kind does so only against a vehicle, and only when it is a magnetron.
/// </summary>
bool WeaponTypeClass::Wave_Is_Reversed_Against(int rtti) const
{
	int setting = -1;
	bool by_default = false;
	switch (rtti) {
		case RTTI_UNIT:
			setting = WaveReverseVehicles;
			by_default = IsMagBeam;
			break;
		case RTTI_BUILDING:
			setting = WaveReverseBuildings;
			break;
		case RTTI_INFANTRY:
			setting = WaveReverseInfantry;
			break;
		case RTTI_AIRCRAFT:
			setting = WaveReverseAircraft;
			break;
		default:
			setting = WaveReverseOthers;
			break;
	}
	return(setting < 0 ? by_default : setting != 0);
}


int WeaponTypeClass::Burst_Delay(int shots_fired) const
{
	int const count = BurstDelays.Count();
	return(PhobosRules::Burst_Delay(count > 0 ? &BurstDelays[0] : nullptr, count, shots_fired));
}


// Reads the AttachEffect.* keys (Phobos); a key the section leaves out keeps its value.
void WeaponTypeClass::Read_Effect_Attach_INI(CCINIClass const & ini)
{
	EffectAttachRules & rules = EffectAttach;
	rules.AttachTypes = Get_Effect_Type_List(ini, IniName, "AttachEffect.AttachTypes", rules.AttachTypes);
	rules.CumulativeSourceMaxCount = ini.Get_Int(IniName, "AttachEffect.CumulativeSourceMaxCount", rules.CumulativeSourceMaxCount);
	rules.IsCumulativeRefreshAll = ini.Get_Bool(IniName, "AttachEffect.CumulativeRefreshAll", rules.IsCumulativeRefreshAll);
	rules.IsCumulativeRefreshAllOnAttach = ini.Get_Bool(IniName, "AttachEffect.CumulativeRefreshAll.OnAttach", rules.IsCumulativeRefreshAllOnAttach);
	rules.IsCumulativeRefreshSameSourceOnly = ini.Get_Bool(IniName, "AttachEffect.CumulativeRefreshSameSourceOnly", rules.IsCumulativeRefreshSameSourceOnly);
	if (ini.Is_Present(IniName, "AttachEffect.ReplaceLongerDuration")) {
		rules.ReplaceLongerDuration = ini.Get_Bool(IniName, "AttachEffect.ReplaceLongerDuration", false) ? 1 : 0;
	}
	rules.RemoveTypes = Get_Effect_Type_List(ini, IniName, "AttachEffect.RemoveTypes", rules.RemoveTypes);
	rules.RemoveGroups = Get_Effect_Group_List(ini, IniName, "AttachEffect.RemoveGroups", rules.RemoveGroups);
	rules.CumulativeRemoveMinCounts = Get_Int_Vector(ini, IniName, "AttachEffect.CumulativeRemoveMinCounts", rules.CumulativeRemoveMinCounts);
	rules.CumulativeRemoveMaxCounts = Get_Int_Vector(ini, IniName, "AttachEffect.CumulativeRemoveMaxCounts", rules.CumulativeRemoveMaxCounts);
	rules.DurationOverrides = Get_Int_Vector(ini, IniName, "AttachEffect.DurationOverrides", rules.DurationOverrides);
}


// Reads the AttachEffect.Required* and Disallowed* keys (Phobos); a key the section leaves out keeps its value.
void WeaponTypeClass::Read_Effect_Requirement_INI(CCINIClass const & ini)
{
	EffectRequirementRules & rules = EffectRequire;
	rules.RequiredTypes = Get_Effect_Type_List(ini, IniName, "AttachEffect.RequiredTypes", rules.RequiredTypes);
	rules.DisallowedTypes = Get_Effect_Type_List(ini, IniName, "AttachEffect.DisallowedTypes", rules.DisallowedTypes);
	rules.RequiredGroups = Get_Effect_Group_List(ini, IniName, "AttachEffect.RequiredGroups", rules.RequiredGroups);
	rules.DisallowedGroups = Get_Effect_Group_List(ini, IniName, "AttachEffect.DisallowedGroups", rules.DisallowedGroups);
	rules.RequiredMinCounts = Get_Int_Vector(ini, IniName, "AttachEffect.RequiredMinCounts", rules.RequiredMinCounts);
	rules.RequiredMaxCounts = Get_Int_Vector(ini, IniName, "AttachEffect.RequiredMaxCounts", rules.RequiredMaxCounts);
	rules.IsRequiredAny = ini.Get_Bool(IniName, "AttachEffect.Required.Any", rules.IsRequiredAny);
	rules.RequiredHouses = Get_Affected_Houses(ini, IniName, "AttachEffect.Required.Houses", rules.RequiredHouses);
	rules.DisallowedMinCounts = Get_Int_Vector(ini, IniName, "AttachEffect.DisallowedMinCounts", rules.DisallowedMinCounts);
	rules.DisallowedMaxCounts = Get_Int_Vector(ini, IniName, "AttachEffect.DisallowedMaxCounts", rules.DisallowedMaxCounts);
	rules.IsDisallowedAny = ini.Get_Bool(IniName, "AttachEffect.Disallowed.Any", rules.IsDisallowedAny);
	rules.DisallowedHouses = Get_Affected_Houses(ini, IniName, "AttachEffect.Disallowed.Houses", rules.DisallowedHouses);
	rules.IsCheckOnFirer = ini.Get_Bool(IniName, "AttachEffect.CheckOnFirer", rules.IsCheckOnFirer);
	rules.IsIgnoreFromSameSource = ini.Get_Bool(IniName, "AttachEffect.IgnoreFromSameSource", rules.IsIgnoreFromSameSource);
	rules.IsSameSourceOnly = ini.Get_Bool(IniName, "AttachEffect.SameSourceOnly", rules.IsSameSourceOnly);
}


// Reads the ExtraWarheads keys (Phobos). The numbered RandomWeights lists are read until one is absent, and an
// unnumbered RandomWeights replaces RandomWeights0, as Phobos reads them.
void WeaponTypeClass::Read_Extra_Warheads_INI(CCINIClass const & ini)
{
	ExtraWarheads = TGet_TypeList<WarheadTypeClass>(ini, IniName, "ExtraWarheads", ExtraWarheads);
	ExtraWarheadsDamageOverrides = Get_Int_Vector(ini, IniName, "ExtraWarheads.DamageOverrides", ExtraWarheadsDamageOverrides);
	ExtraWarheadsDetonationChances = Get_Percent_List(ini, IniName, "ExtraWarheads.DetonationChances", ExtraWarheadsDetonationChances);
	ExtraWarheadsFullDetonation = Get_Switch_List(ini, IniName, "ExtraWarheads.FullDetonation", ExtraWarheadsFullDetonation);
	ExtraWarheadsRollChances = Get_Percent_List(ini, IniName, "ExtraWarheads.RollChances", ExtraWarheadsRollChances);

	std::vector<std::vector<int>> weights;
	for (int roll = 0; ; roll++) {
		char key[64];
		snprintf(key, sizeof(key), "ExtraWarheads.RandomWeights%d", roll);
		std::vector<int> list = Get_Int_Vector(ini, IniName, key, {});
		if (list.empty()) {
			break;
		}
		weights.push_back(std::move(list));
	}
	std::vector<int> first = Get_Int_Vector(ini, IniName, "ExtraWarheads.RandomWeights", {});
	if (!first.empty()) {
		if (weights.empty()) {
			weights.push_back(std::move(first));
		} else {
			weights[0] = std::move(first);
		}
	}
	if (!weights.empty()) {
		ExtraWarheadsRandomWeights = std::move(weights);
	}
}


bool WeaponTypeClass::Has_Target_Filter(void) const
{
	return(CanTarget != PhobosRules::TARGET_ALL || CanTargetHouses != PhobosRules::HOUSE_ALL);
}


bool WeaponTypeClass::Allows_Target(TechnoClass const * firer, AbstractClass const * target) const
{
	if (Has_Target_Filter() && !Phobos_Target_Allowed(target, firer->House, CanTarget, CanTargetHouses)) {
		return(false);
	}
	if (!Keys.Allows_Condition(target->As_TechnoClass())) {
		return(false);
	}
	return(Effect_Requirements_Allow(EffectRequire, WarheadPtr, firer, target));
}


/// <summary>
/// Fetches the weapon of the name specified, creating it if it does not exist yet.
/// Use this routine while processing the rules so that a weapon mentioned before its own
/// section has been read will still resolve to a real object.
/// </summary>
/// <param name="name">The INI name of the weapon desired.</param>
/// <returns>Returns with a pointer to the weapon type of that name.</returns>
WeaponTypeClass * WeaponTypeClass::Find_Or_Make(const char *name)
{
	return(TFind_Or_Make<WeaponTypeClass>(name, Weapons));
}


/// <summary>
/// Finds a weapon that a rules file declared, without creating one.
/// </summary>
/// <returns>Returns with the weapon of that name, or NULL when no rules file declared it.</returns>
WeaponTypeClass * WeaponTypeClass::Find_Declared(const char *name)
{
	WeaponType const type = From_Name(name);
	return(type != WEAPON_NONE ? Weapons[type] : NULL);
}


/***********************************************************************************************
 * Weapon_From_Name -- Conver ASCII name to weapon type ID number.                             *
 *                                                                                             *
 *    This will find the weapon whos name matches that specified and then it will return the   *
 *    weapon ID number associated with it.                                                     *
 *                                                                                             *
 * INPUT:   name  -- Pointer to the ASCII name of the weapon type.                             *
 *                                                                                             *
 * OUTPUT:  Returns with the weapon type ID number that matches the name specified. If no      *
 *          match could be found, then WEAPON_NONE is returned.                                *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/17/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
WeaponType WeaponTypeClass::From_Name(char const * name)
{
	for (int index = 0; index < Weapons.Count(); index++) {
		if (stricmp(Weapons[index]->IniName, name) == 0) {
			return(WeaponType(index));
		}
	}
	return(WEAPON_NONE);
}
