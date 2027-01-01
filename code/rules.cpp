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

/* $Header: /CounterStrike/RULES.CPP 1     3/03/97 10:25a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : RULES.CPP                                                    *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : 05/12/96                                                     *
 *                                                                                             *
 *                  Last Update : September 10, 1996 [JLB]                                     *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   Difficulty_Get -- Fetch the difficulty bias values.                                       *
 *   RulesClass::AI -- Processes the AI control constants from the database.                   *
 *   RulesClass::General -- Process the general main game rules.                               *
 *   RulesClass::Heap_Maximums -- Fetch and process the heap override values.                  *
 *   RulesClass::IQ -- Fetches the IQ control values from the INI database.                    *
 *   RulesClass::Land_Types -- Inits the land type values.                                     *
 *   RulesClass::MPlayer -- Fetch and process the multiplayer default settings.                *
 *   RulesClass::Powerups -- Process the powerup values from the database.                     *
 *   RulesClass::Process -- Fetch the bulk of the rule data from the control file.             *
 *   RulesClass::Recharge -- Process the super weapon recharge statistics.                     *
 *   RulesClass::RulesClass -- Default constructor for rules class object.                     *
 *   RulesClass::Themes -- Fetches the theme control values from the INI database.             *
 *   Techno_Get -- Get rule data common for all techno type objects.                           *
 *   _Scale_To_256 -- Scales a 1..100 number into a 1..255 number.                             *
 *   RulesClass::Difficulty -- Fetch the various difficulty group settings.                    *
 *   RulesClass::Objects -- Fetch all the object characteristic values.                        *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "armortypes.h"
#include "effecttype.h"
#include "phobostarget.h"
#include "phobostechno.h"
#include "rules.h"
#include "mpmode.h"

#include "_bench.h"
#include "_deploymentconfig.h"
#include "_palette.h"
#include "_rules.h"
#include "_warhead.h"
#include "_weapon.h"
#include "addon.h"
#include "airctype.h"
#include "anim.h"
#include "animtype.h"
#include "bench.h"
#include "builtype.h"
#include "bullettype.h"
#include "ccfile.h"
#include "conquer.h"
#include "convert.h"
#include "crc.h"
#include "dbgprint.h"
#include "deploymentconfig.h"
#include "findmake.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "infatype.h"
#include "lasertrail.h"
#include "levitate.h"
#include "mapgen.h"
#include "mission.h"
#include "mods.h"
#include "mouse.h"
#include "movie.h"
#include "numparse.h"
#include "objectkeyrules.h"
#include "overtype.h"
#include "psystype.h"
#include "ptype.h"
#include "savestream.h"
#include "scenario.h"
#include "scheme.h"
#include "script.h"
#include "session.h"
#include "shieldtype.h"
#include "side.h"
#include "smudtype.h"
#include "stimer.h"
#include "strutil.h"
#include "sun.h"
#include "suprtype.h"
#include "swizzle.h"
#include "taskforc.h"
#include "teamtype.h"
#include "techtype.h"
#include "terrtype.h"
#include "tiberium.h"
#include "trim.h"
#include "uicontrol.h"
#include "unittype.h"
#include "vanimtype.h"
#include "vector.h"
#include "warhead.h"
#include "warheadrules.h"
#include "tmission.h"
#include "weapon.h"
#include "xstraw.h"

#include "bench.hh"

#include <algorithm>
#include <array>
#include <cstring>
#include <optional>


void Difficulty_Get(CCINIClass const & ini, DifficultyClass & diff, char const * section);

/***********************************************************************************************
 * _Scale_To_256 -- Scales a 1..100 number into a 1..255 number.                               *
 *                                                                                             *
 *    This is a helper routine that will take a decimal percentage number and convert it       *
 *    into a game based fixed point number.                                                    *
 *                                                                                             *
 * INPUT:   val   -- Decimal percent number to convert.                                        *
 *                                                                                             *
 * OUTPUT:  Returns with the decimal percent number converted to a game fixed point number.    *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/17/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
static inline int _Scale_To_256(int val)
{
	val = 100.0 / (MPH_LIGHT_SPEED + 1) * val;
	val = std::min<int>(val, MPH_LIGHT_SPEED);
	return(val);
}


/***********************************************************************************************
 * RulesClass::RulesClass -- Default constructor for rules class object.                       *
 *                                                                                             *
 *    This is the default constructor for the rules class object. Although it initializes the  *
 *    rule data with default values, it is expected that they will all be overridden by the    *
 *    rules control file.                                                                      *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/17/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
RulesClass::RulesClass(void) :
	TurboBoost(1.5),
	AttackInterval(3),
	AttackDelay(5),
	PowerEmergencyFraction(.75),
	AirstripRatio(.12),
	AirstripLimit(5),
	HelipadRatio(.12),
	HelipadLimit(5),
	TeslaRatio(.16),
	TeslaLimit(10),
	AARatio(.14),
	AALimit(10),
	DefenseRatio(.5),
	DefenseLimit(40),
	WarRatio(.1),
	WarLimit(2),
	BarracksRatio(.16),
	BarracksLimit(2),
	RefineryLimit(4),
	RefineryRatio(.16),
	BaseSizeAdd(3),
	PowerSurplus(50),
	InfantryReserve(2000),
	InfantryBaseMult(2),
	SoloCrateMoney(2000),
	CrateMoneyBonus(900),
	IsArmorCrateStacking(false),
	IsFirepowerCrateStacking(false),
	UnitCrateType(NULL),
	PatrolTime(.016),
	CloakDelay(0),
	GameSpeedBias(1),
	NervousBias(1),
	ExplosionSpread(.5),
	SupressRadius(CELL_LEPTON_W),
	MaxIQ(5),
	IQSuperWeapons(4),
	IQProduction(5),
	IQGuardArea(4),
	IQRepairSell(3),
	IQCrush(2),
	IQScatter(3),
	IQContentScan(4),
	IQAircraft(4),
	IQHarvester(3),
	IQSellBack(2),
	AIBaseSpacing(1),
	AIPlacementSearchFailures(3),
	AINavalYardAdjacency(20),
	SilverCrate(CRATE_HEAL_BASE),
	WoodCrate(CRATE_MONEY),
	WaterCrate(CRATE_MONEY),
	CrateMinimum(1),
	CrateMaximum(255),
	LZScanRadius(16*CELL_LEPTON_W),
	FlareAnim(NULL),
	MPMoney(3000),
	MPMaxMoney(10000),
	MPUnitCount(10),
	MPBuildLevel(10),
	IsMPShadowGrow(true),
	IsMPBasesOn(true),
	IsMPTiberiumGrow(true),
	IsMPCrates(true),
	IsMPAIPlayers(false),
	IsMPCaptureTheFlag(false),
	IsMPBridgeDestruction(true),
	IsMPShortGame(false),
	IsMPBuildOffAlly(true),
	IsMPFogOfWar(false),
	IsMPMCVRedeploys(true),
	IsMPMultiEngineer(false),
	IsMPSuperWeapons(true),
	MPGameSpeed(6),
	MPComputerAI(ComputerAIType::CLASSIC),
	AttackPlans(Built_In_Attack_Plans()),
	AdvancedAIOrders(40),
	DropZoneRadius(4*CELL_LEPTON_W),
	MessageDelay(.6),
	SavourDelay(.03),
	MaxPlayers(MAX_NETWORK_PLAYERS),
	BaseDefenseDelay(.25),
	SuspendPriority(20),
	SuspendDelay(2),
	AlliedSurvivorDivisor(200),
	SovietSurvivorDivisor(100),
	ThirdSurvivorDivisor(300),
	ReloadRate(.05),
	AutocreateTime(5),
	BuildupTime(.05),
	HarvesterLoadRate(2),
	HarvesterDumpRate(.016),
	IsHarvesterScanAfterUnload(false),
	IsDecloakDamagedTargets(true),
	IsAmphibiousUnload(false),
	IsNoQueueUpToUnload(false),
	IsExtendedAircraftMissions(false),
	ExtendedAircraftMissionsUnlandDamage(-1),
	IsNoQueueUpToEnter(false),
	NoQueueUpToEnterBoardDistance(384),
	IsAmphibiousEnter(false),
	IsAttackMoveAggressive(false),
	IsAttackMoveUpdateTarget(false),
	IsAttackMoveIgnoreWeaponCheck(false),
	IsApproachTargetStopWhenInRange(false),
	AIAttackMoveTargetingDelay(-1),
	PlayerAttackMoveTargetingDelay(-1),
	IsCombatAlert(false),
	CombatAlertDefault(-1),
	IsCombatAlertIgnoreBuilding(true),
	IsCombatAlertSuppressIfInScreen(true),
	CombatAlertInterval(150),
	IsCombatAlertSuppressIfAllyDamage(true),
	IsCombatAlertMakeAVoice(true),
	IsCombatAlertUseFeedbackVoice(true),
	IsCombatAlertUseAttackVoice(true),
	IsCombatAlertUseEVA(true),
	IsRepairBaseNodes(false),
	IsPromoteIncludeSpawns(false),
	IsOpenToppedIgnoreRangefinding(false),
	IsOpenToppedUseTransportRangeModifiers(false),
	IsOpenToppedCheckTransportDisableWeapons(false),
	IsMindControlIgnoreSize(true),
	MindControlLinkVisibleToHouse(PhobosRules::HOUSE_ALL),
	IsMultiMindControlReleaseVictim(false),
	IsShieldApplyArmorMult(false),
	IsProjectileInterceptable(false),
	IsInterceptorGuardRangeCylindrical(false),
	IsInterceptorApplyFirepowerMult(true),
	IsCritApplyChancePerTarget(false),
	IsCritExtraDamageApplyFirepowerMult(false),
	IsSplitsTargetingDistanceCylindrical(false),
	IsSplitsAllowRepeatTargets(false),
	IsSplitsUseWeaponTargeting(false),
	IsAirburstUseCluster(false),
	IsAirburstTargetAsSourceSkipHeight(false),
	IsAirburstWeaponApplyFirepowerMult(false),
	IsCritAnimOnAffectedTargets(false),
	IsCritSuppressWhenIntercepted(false),
	IsBuildingTypeSelectable(false),
	IsAttachEffectReplaceLongerDuration(false),
	IsDiscardOnSequencesImmediate(true),
	IsDiscardOnMoveBasedOnDestination(false),
	IsDiscardOnConsiderHarvestingAsStationary(true),
	IsAttachEffectsAttachOnOwnerChange(false),
	IsForceWeaponInRangeTechnoOnly(true),
	IsForceWeaponInRangeApplyRangeModifiers(false),
	IsForceAAWeaponInRangeApplyRangeModifiers(false),
	IsBuildingProductionQueue(false),
	IsExplodesKillPassengers(true),
	AtomDamage(1000),
	Diff(),
	IsComputerParanoid(true),
	AlliesAllowed(false),
	AllyChangeAllowed(true),
	IsCurleyShuffle(false),
	IsMultiMCV(false),
	IsRecheckPrerequisites(true),
	IsLargeSidebarStrips(false),
	IsUseCameoSortOrder(false),
	IsSortCameoByName(false),
	AircraftWaypointReload(true),
	PathUnrestrictedFallback(false),
	WaypointAttackFromFirst(true),
	IsBlendedFog(true),
	IsCompEasyBonus(true),
	IsFineDifficulty(false),
	IsExplosiveHarvester(false),
	TiberiumExplosiveWarhead(NULL),
	TiberiumExplosiveAnim(NULL),
	IsHealthBar(true),
	IsAllyReveal(true),
	IsSeparate(false),
	IsTreeTarget(false),
	IsNamed(false),
	IsAutoCrush(false),
	IsSmartDefense(false),
	IsScatter(false),
	GrowthRate(2),
	ShroudRate(4),
	FogRate(.05),
	IceGrowthRate(1),
	VeinGrowthRate(1),
	IceSolidifyDelay(500),
	AmbientLightChangeRate(.2),
	AmbientLightChangeStep(.1),
	CrateTime(10),
	TimerWarning(2),
	TiberiumTransmogrify(0),
	IsTiberiumSpreadFix(false),
	IsTiberiumDamageEnabled(false),
	IsTiberiumHealEnabled(false),
	NukeTime(14),
	EMPulseTime(5),
	IonCannonTime(10),
	FirestormTime(10),
	SpeakDelay(2),
	DamageDelay(1),
	StealthSpeakDelay(0),
	SubterraneanSpeakDelay(0),
	IsDegradeEnabled(false),
	DegradePercentage(-1.0),
	DegradeAmountNormal(0),
	DegradeAmountConsumer(1),
	Gravity(3),
	LeptonsPerSightIncrease(50),
	Incoming(MPH_IMMOBILE),
	MinDamage(1),
	MaxDamage(1000),
	RepairStep(5),
	RepairPercent(.25),
	IRepairStep(1),
	URepairStep(-1),
	CampaignMoneyDeltaEasy(5000),
	CampaignMoneyDeltaHard(-5000),
	RepairRate(.016),
	URepairRate(.016),
	IRepairRate(.016),
	SelfHealStep(1),
	SelfHealRate(-1),
	SelfHealCap(-1),
	ConditionGreen(1),
	ConditionYellow(.5),
	ConditionRed(.5),
	RandomAnimateTime(.083),
	CloseEnoughDistance(5 * CELL_LEPTON / 2),
	StrayDistance(2 * CELL_LEPTON),
	RelaxedStrayDistance(2 * CELL_LEPTON),
	GuardModeStrayDistance(2 * CELL_LEPTON),
	CrushDistance(3 * CELL_LEPTON / 2),
	CrateRadius(5 * CELL_LEPTON / 2),
	HomingScatter(2 * CELL_LEPTON),
	BallisticScatter(CELL_LEPTON),
	RefundPercent(.5),
	BridgeStrength(1000),
	BuildSpeedBias(1),
	C4Delay(.03),
	RepairThreshhold(1000),
	PathDelay(.016),
	BlockagePathDelay(4 * TICKS_PER_SECOND),
	MovieTime(.25),
	TiberiumShortScan(6 * CELL_LEPTON),
	TiberiumLongScan(32 * CELL_LEPTON),
	HarvesterTooFarDistance(5),
	ChronoHarvTooFarDistance(50),
	ChronoDelay(60),
	ChronoReinfDelay(60),
	ChronoTrigger(true),
	ChronoDistanceFactor(32),
	ChronoMinimumDelay(0),
	ChronoRangeMinimum(0),
	ChronoErasedSuperWeapons(false),
	UndeployScattersInfantry(false),
	IsHouseDoesNotOwnAtMost(true),
	TreeStrength(25),
	TeamDelays(),
	AIHateDelays(),
	DissolveUnfilledTeamDelay(5000),
	AIIonCannonConYardValue(),
	AIIonCannonWarFactoryValue(),
	AIIonCannonPowerValue(),
	AIIonCannonEngineerValue(),
	AIIonCannonThiefValue(),
	AIIonCannonHarvesterValue(),
	AIIonCannonMCVValue(),
	AIIonCannonAPCValue(),
	AIIonCannonBaseDefenseValue(),
	AIIonCannonPlugValue(),
	AIIonCannonHelipadValue(),
	AIIonCannonTempleValue(),
	AIIonCannonTechCenterValue(),
	AIAlternateProductionCreditCutoff(1000),
	MultiplayerAICreditMultipliers(),
	MinimumAIDefensiveTeams(),
	MaximumAIDefensiveTeams(),
	TotalAITeamCap(),
	AIUseTurbineUpgradeChance(1),
	FillEarliestTeamProbability(),
	LightningFrequency(250),
	LightningRandomness(75),
	LightningDamage(500),
	LightningDuration(20),
	LightningDeferment(31),
	CollapseChance(100),
	WeedCapacity(0),
	ExtraUnitLight(0),
	ExtraInfantryLight(0),
	ExtraAircraftLight(0),
	IsRevealByHeight(true),
	IsShroudedSubteranneanMovesAllowed(false),
	IsShroudGrow(false),
	NodAIBuildsWalls(true),
	AIBuildsWalls(false),
	UseMinDefenseRule(true),
	EMPulseSparkles(NULL),
	WebbedInfantry(NULL),
	JumpjetCloakDetectionRadius(0),
	DropPodInfantryMinimum(3),
	DropPodInfantryMaximum(5),
	DropPodTypes(),
	TalkBubbleTime(5 * TIMER_SECOND),
	PrerequisiteGDIFactory(),
	PrerequisiteNodFactory(),
	EngineerCaptureLevel(1),
	EngineerDamage(0),
	IsEngineerAlwaysCaptureTech(true),
	IsRepairStopOnInsufficientFunds(true),
	IsTogglePowerAllowed(false),
	IsUnitsUnsellable(false),
	IsDamageAirConsiderBridges(false),
	IsTypeSelectUseDeploy(true),
	IsEnemyWrench(true),
	AmmoCrateDamage(100),
	OverlayExplodeThreshold(0),
	OccupyDamageMultiplier(1.0),
	OpenToppedDamageMultiplier(1.0),
	BerserkROFMultiplier(0.5),
	CrushSpeed(1.0),
	OpenToppedRangeBonus(0),
	OpenTransportRangeBonus(0),
	OpenTransportDamageMultiplier(1.0),
	IsAutoDeathAllowLimboed(true),
	IsAutoDeathTechnosDontExistAllowLimboed(false),
	IsAutoDeathTechnosExistAllowLimboed(false),
	IsShrapnelAffectsGround(false),
	IsShrapnelAffectsBuildings(false),
	BunkerDamageMultiplier(1.0),
	BunkerROFMultiplier(1.0),
	BunkerWeaponRangeBonus(2),
	BunkerWallsUpSound(VOC_NONE),
	BunkerWallsDownSound(VOC_NONE),
	EnterBioReactorSound(VOC_NONE),
	LeaveBioReactorSound(VOC_NONE),
	OpenToppedWarpDistance(5),
	EMPAIRecoverMission(MISSION_NONE),
	IvanWarhead(NULL),
	IvanDamage(0),
	IvanTimedDelay(0),
	IsCanDetonateTimeBomb(false),
	IsCanDetonateDeathBomb(false),
	IsAutoRepel(false),
	IsPlayerAutoRepel(false),
	IsChronoInfantryCrush(true),
	IsCloningFacilityIgnoresFactories(true),
	DisplayCreditsDelay(0.02),
	IsBountyDisplay(false),
	IsSuperBarAllowByDefault(true),
	IsSuperBarKeys(false),
	IsSuperBarToggleKey(false),
	IsPowerDeltaForced(false),
	IsHarvesterCounterForced(false),
	SupportPowersTabForce(FORCE_NONE),
	CameoLabelPlatesForce(FORCE_NONE),
	AirstrikeRechargeCueForce(FORCE_NONE),
	BlockedPlacementCrossForce(FORCE_NONE),
	KeepMoviesPlayingForce(FORCE_NONE),
	EffectsOverBuildingsForce(FORCE_NONE),
	IsEnemyInsignia(true),
	IsKeepAliveSet(false),
	DeathWeapon(NULL),
	IvanIconFlickerRate(0),
	BombTickingSound(VOC_NONE),
	BombAttachSound(VOC_NONE),
	OccupyROFMultiplier(1.0),
	OccupyWeaponRange(5),
	IronCurtainDuration(0),
	IronCurtainInvokeAnim(NULL),
	NukeTakeOff(NULL),
	ChronoPlacement(NULL),
	ChronoBlast(NULL),
	ChronoBlastDest(NULL),
	WarpIn(NULL),
	WarpOut(NULL),
	WarpAway(NULL),
	ChronoSparkle1(NULL),
	ChronoInSound(VOC_NONE),
	ChronoOutSound(VOC_NONE),
	LetsDoTheTimeWarpOutAgain(VOC_NONE),
	LetsDoTheTimeWarpInAgain(VOC_NONE),
	AllyParaDropInf(),
	AllyParaDropNum(),
	SovParaDropInf(),
	SovParaDropNum(),
	YuriParaDropInf(),
	YuriParaDropNum(),
	AmerParaDropInf(),
	AmerParaDropNum(),
	ParadropRadius(1024),
	ParadropInUsableArea(true),
	SpyPlaneCamera(VOC_NONE),
	SpyPlaneCameraFrames(16),
	LightningStormDuration(900),
	LightningStormDeferment(250),
	LightningStormDamage(200),
	LightningWarhead(NULL),
	LightningHitDelay(90),
	LightningScatterDelay(10),
	LightningCellSpread(10),
	LightningRodRange(4),
	LightningSeparation(3),
	LightningPrintText(true),
	WeatherConClouds(),
	WeatherConBolts(),
	WeatherConBoltExplosion(NULL),
	LightningSounds(),
	StormSound(VOC_NONE),
	PsychicRevealRadius(3),
	PsychicRevealActivateSound(VOC_NONE),
	GeneticMutatorActivateSound(VOC_NONE),
	PsychicDominatorActivateSound(VOC_NONE),
	MutateExplosion(false),
	MutateFriendly(true),
	MutateWarhead(NULL),
	MutateExplosionWarhead(NULL),
	AnimToInfantry(),
	ForceShieldRadius(10),
	ForceShieldDuration(400),
	ForceShieldBlackoutDuration(800),
	ForceShieldPlayFadeSoundTime(50),
	ForceShieldInvokeAnim(NULL),
	DominatorFirstAnim(NULL),
	DominatorSecondAnim(NULL),
	DominatorFireAtPercentage(50),
	DominatorDamage(50),
	DominatorWarhead(NULL),
	DominatorCaptureRange(2),
	PermaControlledAnimationType(NULL),
	ControlledAnimationType(NULL),
	YuriMindControlSound(VOC_NONE),
	CreateUnitSound(VOC_NONE),
	CreateInfantrySound(VOC_NONE),
	CreateAircraftSound(VOC_NONE),
	ImpactLandSound(VOC_NONE),
	ImpactWaterSound(VOC_NONE),
	BuildingDamageSound(VOC_NONE),
	DiskLaserChargeUp(VOC_NONE),
	AirstrikeAttackVoice(VOC_NONE),
	AirstrikeAbortSound(VOC_NONE),
	SlavesFreeSound(VOC_NONE),
	SlaveMinerSlaveScan(LEPTON(0x1000)),
	SlaveMinerShortScan(LEPTON(0x500)),
	SlaveMinerLongScan(LEPTON(0x5000)),
	SlaveMinerScanCorrection(LEPTON(0x300)),
	SlaveMinerKickFrameDelay(INT_MAX),
	CrateMoneySound(VOC_NONE),
	CrateRevealSound(VOC_NONE),
	CrateFireSound(VOC_NONE),
	CrateArmourSound(VOC_NONE),
	CrateSpeedSound(VOC_NONE),
	CrateUnitSound(VOC_NONE),
	CratePromoteSound(VOC_NONE),
	RadColor(0, 0, 0),
	RadDurationMultiple(0),
	RadApplicationDelay(0),
	RadLevelMax(0),
	ElevationIncrement(0),
	ElevationIncrementBonus(1.0),
	ElevationBonusCap(0.0),
	RadLevelDelay(0),
	RadLightDelay(0),
	RadLevelFactor(0.0),
	RadLightFactor(0.0),
	RadTintFactor(0.0),
	RadSiteWarhead(NULL),
	ChronoBeamColor(0, 0, 0),
	LineTrailColorOverride(0, 0, 0),
	LaserTargetColor(0),
	IronCurtainColor(0),
	ForceShieldColor(0),
	BerserkColor(0),
	MindClearedSound(VOC_NONE),
	IsRemoveMindControlSilent(false),
	IsMindControlPermanentReplaceSilent(false),
	IsRadialIndicatorVisibilitySet(false),
	RadialIndicatorVisibility(PhobosRules::HOUSE_ALLIES),
	MasterMindOverloadDeathSound(VOC_NONE),
	MindControlAttackLineFrames(0),
	OverloadCount(),
	OverloadDamage(),
	OverloadFrames(),
	AIMinorSuperReadyPercent(0.8),
	AISuperDefenseProbability(),
	AISuperDefenseFrames(25),
	AISuperDefenseDistance(10),
	AICaptureNormal(),
	AICaptureWounded(),
	AICaptureLowPower(),
	AICaptureLowMoney(),
	AICaptureLowMoneyMark(0),
	AICaptureWoundedMark(0.0),
	LargeVisceroid(NULL),
	SmallVisceroid(NULL),
	UnloadingHarvester(NULL),
	AttackingAircraftSightRange(5),
	TunnelSpeed(1),
	TiberiumHeal(1.0/60.0),
	HSBuilding(),
	IsFreeMCV(true),
	IsBerzerkAllowed(false),
	PoseDir(DIR_N),
	DeployDir(DIR_N),
	DropPodPuff(NULL),
	WaypointAnimationSpeed(12),
	BarrelExplode(NULL),
	BarrelDebris(),
	BarrelParticle(NULL),
	RadarEventColorSpeed(.05f),
	RadarEventMinRadius(5),
	RadarEventSpeed(1),
	RadarEventRotationSpeed(.1f),
	FlashFrameTime(7),
	RadarCombatFlashTime(21),
	MaxWaypointPathLength(15),
	Wake(NULL),
	OreTwinkle(NULL),
	WeaponNullifyAnim(NULL),
	OreTwinkleChance(50),
	FlamingInfantry(NULL),
	AITriggerSuccessWeightDelta(1),
	AITriggerFailureWeightDelta(-1),
	AITriggerTrackRecordCoefficient(1),
	VeinholeMonsterStrength(10000),
	MaxVeinholeGrowth(1000),
	VeinholeGrowthRate(100),
	VeinholeShrinkRate(100),
	VeinAttack(NULL),
	VeinDamage(2),
	MaximumQueuedObjects(5),
	AircraftFogReveal(6),
	WoodCrateImg(NULL),
	CrateImg(NULL),
	WaterCrateImg(NULL),
	DropPod(),
	DeadBodies(),
	MetallicDebris(),
	BridgeExplosions(),
	DigSound(VOC_NONE),
	Dig(NULL),
	IonBlast(NULL),
	IonBeam(NULL),
	InfantryExplode(NULL),
	InfantryHeadPop(NULL),
	InfantryNuked(NULL),
	InfantryVirus(NULL),
	InfantryMutate(NULL),
	InfantryBrute(NULL),
	InfantryElectrocuted(NULL),
	AtmosphereEntry(NULL),
	PrerequisitePower(),
	PrerequisiteFactory(),
	PrerequisiteBarracks(),
	PrerequisiteRadar(),
	PrerequisiteTech(),
	PrerequisiteProc(),
	PrerequisiteProcAlternate(),
	GateUpSound(VOC_NONE),
	SpySatActivationSound(VOC_NONE),
	SpySatDeactivationSound(VOC_NONE),
	EnterGrinderSound(VOC_NONE),
	GateDownSound(VOC_NONE),
	JumpjetTurnRate(3),
	JumpjetSpeed(30),
	JumpjetClimb(5),
	JumpjetCruiseHeight(400),
	JumpjetAcceleration(.25),
	JumpjetWobblesPerSecond(.25),
	JumpjetWobbleDeviation(40),
	RadarEventSuppressionDistances(),
	RadarEventVisibilityDurations(),
	RadarEventDurations(),
	IonCannonDamage(700),
	RailgunDamageRadius(CELL_LEPTON / 2),
	ZoomInFactor(2),
	ScriptedCameraHeight(900),
	MenuBattleViewHeight(1080),
	ConditionRedSparkingProbability(.02),
	ConditionYellowSparkingProbability(.01),
	TiberiumExplosionDamage(100),
	TiberiumStrength(10),
	MinLowPowerProductionSpeed(.5),
	MaxLowPowerProductionSpeed(.9),
	LowPowerPenaltyModifier(1.0),
	MultipleFactory(1),
	MultipleFactoryCap(0),
	MaximumCheerRate(1),
	IsAttackCursorOnDisguise(false),
	CraterLevel(0),
	TreeFlammability(.1),
	MissileSpeedVar(.25),
	MissileROTVar(.25),
	MissileSafetyAltitude(500),
	ApproachTargetResetMultiplier(1),
	DropPodWeapon(NULL),
	IsDropPodTrailerSet(false),
	DropPodTrailer(NULL),
	DropPodHeight(1500),
	DropPodSpeed(40),
	DropPodAngle(M_PI/2), /// 90 deg
	ScrollMultiplier(1),
	DirectRockingCoefficient(1),
	FallBackCoefficient(1),
	VoxelSpecularStrength(3),
	VoxelShadeScale(16),
	VoxelSpecularFromView(false),
	CrewEscape(.5),
	ThreatPerOccupant(5),
	ShakeScreen(400),
	HoverHeight(120),
	HoverBob(30),
	HoverBoost(1.3),
	HoverAcceleration(.03),
	HoverBrake(.03),
	HoverDampen(.8),
	PlacementDelay(.05),
	ExplosiveVoxelDebris(),
	TireVoxelDebris(NULL),
	ScrapVoxelDebris(NULL),
	BridgeVoxelMax(3),
	CloakingStages(9),
	RevealTriggerRadius(5),
	IceCrackingWeight(2),
	IceBreakingWeight(4),
	ShipSinkingWeight(3),
	IsAlliedWallTransparency(false),
	IsMissileLaunchHoldsMove(true),
	IsAlliedSolidTransparency(false),
	ParachuteMaxFallRate(-3),
	NoParachuteMaxFallRate(-100),
	IceCrackSounds(),
	CliffBackImpassability(0),
	VeteranRatio(10),
	VeteranCombat(1),
	VeteranCritChance(1.0),
	VeteranSpeed(1),
	VeteranSight(1),
	VeteranArmor(1),
	VeteranROF(1),
	VeteranCap(1),
	CloakSound(VOC_NONE),
	DecloakSound(VOC_NONE),
	IsDecloakSoundSet(false),
	SellSound(VOC_NONE),
	GameClosed(VOC_NONE),
	IncomingMessage(VOC_NONE),
	SystemError(VOC_NONE),
	OptionsChanged(VOC_NONE),
	GameForming(VOC_NONE),
	PlayerLeft(VOC_NONE),
	PlayerJoined(VOC_NONE),
	Construction(VOC_NONE),
	CreditTicks(),
	BuildingDieSound(VOC_NONE),
	BuildingSlam(VOC_NONE),
	RadarOn(VOC_NONE),
	RadarOff(VOC_NONE),
	ScoldSound(VOC_NONE),
	GUIMainButtonSound(VOC_NONE),
	BaseUnderAttackSound(VOC_NONE),
	GUITabSound(VOC_NONE),
	GUIBuildSound(VOC_NONE),
	TeslaCharge(VOC_NONE),
	TeslaZap(VOC_NONE),
	GenericClick(VOC_NONE),
	GenericBeep(VOC_NONE),
	StartPlanningModeSound(VOC_NONE),
	EndPlanningModeSound(VOC_NONE),
	PlaceBeaconSound(VOC_NONE),
	AddPlanningModeCommandSound(VOC_NONE),
	BlowupSound(VOC_NONE),
	HealCrateSound(VOC_NONE),
	ChuteSound(VOC_NONE),
	StopSound(VOC_NONE),
	GuardSound(VOC_NONE),
	UpgradeVeteranSound(VOC_NONE),
	UpgradeEliteSound(VOC_NONE),
	EliteFlashTimer(100),
	VeteranFlashTimer(0),
	IsIronCurtainFlash(true),
	DetailMinFrameRateNormal(15),
	DetailBufferZoneWidth(5),
	BuildingGarrisonedSound(VOC_NONE),
	BuildingAbandonedSound(VOC_NONE),
	BuildingRepairedSound(VOC_NONE),
	ScatterSound(VOC_NONE),
	DeploySound(VOC_NONE),
	CheerSound(VOC_NONE),
	LightningSound(VOC_NONE),
	SinkingSound(VOC_NONE),
	RepairBridgeSound(VOC_NONE),
	VoiceIFVRepair(VOC_NONE),
	WorstLowPowerBuildRateCoefficient(.3),
	BestLowPowerBuildRateCoefficient(.75),
	WallBuildSpeedCoefficient(.5),
	ChargeToDrainRatio(3),
	DamageToFirestormDamageCoefficient(.1),
	TrackedUphill(1),
	TrackedDownhill(1),
	WheeledUphill(1),
	WheeledDownhill(1),
	SpotlightMovementRadius(2000),
	SpotlightLocationRadius(1000),
	SpotlightSpeed(.05),
	SpotlightAcceleration(.005),
	SpotlightAngle(20),
	SpotlightRadius(175),
	WindDirection(FACING_NONE),
	CameraRange(9*CELL_LEPTON_W),
	FlightLevel(500),
	BuildingDrop(VOC_NONE),
	Scorches(),
	Scorches1(),
	Scorches2(),
	Scorches3(),
	Scorches4(),
	Craters(),
	RepairBay(),
	GDIGateOne(NULL),
	GDIGateTwo(NULL),
	NodGateOne(NULL),
	NodGateTwo(NULL),
	WallTower(NULL),
	GDIPowerPlant(NULL),
	GDIPowerTurbine(NULL),
	NodRegularPower(NULL),
	NodAdvancedPower(NULL),
	ThirdPowerPlant(NULL),
	GDIFirestormGenerator(NULL),
	GDIHunterSeeker(NULL),
	NodHunterSeeker(NULL),
	BuildConst(),
	BuildPower(),
	BuildRefinery(),
	Shipyard(),
	BuildBarracks(),
	BuildTech(),
	BuildWeapons(),
	BuildDefense(),
	BuildPDefense(),
	BuildAA(),
	AlliedBaseDefenses(),
	AlliedBaseDefenseCounts(),
	SovietBaseDefenseCounts(),
	ThirdBaseDefenseCounts(),
	AIExtraRefineries(),
	AISlaveMinerNumber(),
	AIRestrictReplaceTime(0),
	MaximumBuildingPlacementFailures(5),
	AIPickWallDefensePercent(),
	HarvestersPerRefinery(),
	SovietBaseDefenses(),
	ThirdBaseDefenses(),
	AISafeDistance(8),
	AIFriendlyDistance(NO_FRIENDLY_DISTANCE),
	PurifierBonus(0.25),
	AIVirtualPurifiers(),
	SpyPowerBlackout(0),
	SpyMoneyStealPercent(0.5),
	SelfHealInfantryFrames(1000),
	SelfHealInfantryAmount(1),
	SelfHealUnitFrames(1000),
	SelfHealUnitAmount(1),
	BuildHelipad(),
	BuildRadar(),
	ConcreteWalls(),
	NSGates(),
	EWGates(),
	GDIWallDefense(6),
	GDIWallDefenseCoefficient(3),
	NodBaseDefenseCoefficient(1),
	GDIBaseDefenseCoefficient(1),
	ComputerBaseDefenseResponse(3),
	AIDetectDisguise(false),
	FireSaleKeepThreshold(8),
	FireSaleStructureWeight(2),
	MaximumBaseDefenseValue(60),
	BaseUnit(),
	HarvesterUnit(),
	PadAircraft(),
	SecretInfantry(),
	SecretUnits(),
	SecretBuildings(),
	NeutralTechBuildings(),
	OnFire(),
	TreeFire(),
	Smoke1(NULL),
	Smoke2(NULL),
	FirestormActiveAnim(NULL),
	FirestormIdleAnim(NULL),
	FirestormAirAnim(NULL),
	FirestormGroundAnim(NULL),
	MoveFlash(NULL),
	Behind(NULL),
	BombParachute(NULL),
	Parachute(NULL),
	GuardAreaTargetingDelay(36),
	NormalTargetingDelay(27),
	IsKeepWarheadVerses(false),
	IsKeepWarheadVersesSet(false),
	IsEMEffectPulse(true),
	IsEMEffectPulseSet(false),
	IsMoveToCellWide(false),
	IsMoveToCellWideSet(false),
	PrismType(NULL),
	PrismSupportModifier(100),
	PrismSupportMax(8),
	PrismSupportDelay(100),
	PrismSupportDuration(15),
	PrismSupportScale(100),
	SplashList(),
	DefaultMirageDisguises(),
	InfantryBlinkDisguiseTime(0),
	DisabledDisguiseDetectionPercent(),
	SmallFire(NULL),
	LargeFire(NULL),
	IsAnimationFires(false),
	IsRing1Glow(false),
	IsBodyFrameFromIdle(true),
	Paratrooper(NULL),
	Disguise(NULL),
	AlliedDisguise(NULL),
	SovietDisguise(NULL),
	ThirdDisguise(NULL),
	Technician(NULL),
	Engineer(NULL),
	Pilot(NULL),
	AlliedCrew(NULL),
	SovietCrew(NULL),
	ThirdCrew(NULL),
	FlameDamage(NULL),
	FlameDamage2(NULL),
	NukeWarhead(NULL),
	NukeProjectile(NULL),
	NukeDown(NULL),
	EMPulseWarhead(NULL),
	EMPulseProjectile(NULL),
	C4Warhead(NULL),
	CrushWarhead(NULL),
	FallingDamageMultiplier(1.0),
	CurrentStrengthDamage(true),
	DrainMoneyFrameDelay(30),
	DrainMoneyAmount(30),
	DrainAnimationType(NULL),
	V3Warhead(NULL),
	V3EliteWarhead(NULL),
	DMislWarhead(NULL),
	DMislEliteWarhead(NULL),
	CMislWarhead(NULL),
	CMislEliteWarhead(NULL),
	IonCannonWarhead(NULL),
	FirestormWarhead(NULL),
	VeinholeWarhead(NULL),
	IonStormWarhead(NULL),
	VeinholeTypeClass(NULL),
	DefaultLargeGreySmokeSystem(NULL),
	DefaultSmallGreySmokeSystem(NULL),
	DefaultSparkSystem(NULL),
	DefaultLargeRedSmokeSystem(NULL),
	DefaultSmallRedSmokeSystem(NULL),
	DefaultDebrisSmokeSystem(NULL),
	DefaultFireStreamSystem(NULL),
	DefaultFirestormExplosionSystem(NULL),
	DefaultTestParticleSystem(NULL),
	DefaultRepairParticleSystem(NULL),
	MyEffectivenessCoefficientDefault(0),
	TargetEffectivenessCoefficientDefault(0),
	TargetSpecialThreatCoefficientDefault(0),
	TargetStrengthCoefficientDefault(0),
	TargetDistanceCoefficientDefault(0),
	DumbMyEffectivenessCoefficient(0),
	DumbTargetEffectivenessCoefficient(0),
	DumbTargetSpecialThreatCoefficient(0),
	DumbTargetStrengthCoefficient(0),
	DumbTargetDistanceCoefficient(0),
	EnemyHouseThreatBonus(0),
	HunterSeekerDetonateProximity(0),
	HunterSeekerDescendProximity(0),
	HunterSeekerDescentSpeed(0),
	HunterSeekerAscentSpeed(0),
	HunterSeekerEmergeSpeed(0),
	QuakeDamagePercent(0),
	QuakeChance(0)
{
	AIAutoDeployFrameDelay.Add(15);
	AIAutoDeployFrameDelay.Add(25);
	AIAutoDeployFrameDelay.Add(100);
}


/// <summary>
/// Destructor for the rules class object.
/// The rules own nothing that needs releasing -- the type objects they point at belong to
/// their own heaps and outlive the rules.
/// </summary>
RulesClass::~RulesClass(void)
{

}


// gamemd never reads CraterLevel, and the stock rule files set it to 1. Each stock layer loses
// the entry before its values are read, so only a mod or map that sets it turns craters on.
void Drop_Stock_CraterLevel(CCINIClass & ini)
{
	ini.Clear("General", "CraterLevel");
}


/// <summary>
/// Puts the rules, the land types, the mission controls and the crates back to their defaults, and reads the
/// multiplayer defaults, which the menus show before any game has read its rules.
/// </summary>
void RulesClass::Reset(void)
{
	struct CrateTables
	{
		std::array<int, CRATE_COUNT> Shares = std::to_array(CrateShares);
		std::array<AnimType, CRATE_COUNT> Anims = std::to_array(CrateAnims);
		std::array<double, CRATE_COUNT> Data = std::to_array(CrateData);
		std::array<bool, CRATE_COUNT> Naval = std::to_array(CrateNaval);
	};
	// The first call comes before any game has read a rules file, so the tables still hold what the program gives them.
	static CrateTables const crates;
	std::copy(crates.Shares.begin(), crates.Shares.end(), CrateShares);
	std::copy(crates.Anims.begin(), crates.Anims.end(), CrateAnims);
	std::copy(crates.Data.begin(), crates.Data.end(), CrateData);
	std::copy(crates.Naval.begin(), crates.Naval.end(), CrateNaval);

	// Static storage starts as zeros, so a member the constructor does not set is the same on every machine.
	static RulesClass const defaults;
	*this = defaults;
	std::fill(std::begin(::Ground), std::end(::Ground), GroundType());
	std::fill(std::begin(MissionControl), std::end(MissionControl), MissionControlClass());
	TechnoTypeClass::RadarJammersExist = false;
	TechnoTypeClass::RadarJamInterval = 0;
	PhobosTechnoKeys::BuildGroupsExist = false;
	TechnoTypeClass::InterceptorsExist = false;
	SuperWeaponTypeClass::BatteryTypesExist = false;
	PhobosBuildingKeys::EnhancersExist = false;
	PhobosBuildingKeys::ExcludedFactoriesExist = false;

	if (RuleINI != NULL) {
		MPlayer(*RuleINI);
	}
	MPlayer(MPRuleINI);
}


static std::optional<RulesClass> LobbyRules;


RulesClass const & Lobby_Rules(void)
{
	if (!LobbyRules.has_value()) {
		LobbyRules.emplace();
		LobbyRules->MPlayer(*RuleINI);
		LobbyRules->MPlayer(MPRuleINI);
	}
	return(*LobbyRules);
}


void Forget_Lobby_Rules(void)
{
	LobbyRules.reset();
}


/// <summary>
/// Builds the game's rule data from scratch.
/// This routine wipes every object type heap clean, reloads the art database, and then
/// processes the rule file supplied. The language, Firestorm and multiplayer rule files are
/// layered over the top afterwards, so that each may override what came before it. The
/// caller's own overrides are applied after this returns, so a scenario outranks them all.
/// </summary>
/// <remarks>Every type object in the game is destroyed here, so nothing may be holding a
/// pointer to one when this routine is called. The values are reset first, so one no file
/// names has its default and not what the last game's map or mission gave it.</remarks>
void RulesClass::Initialize(CCINIClass const & ini)
{
	Reset();

	while (ColorSchemes.Count()) {
		delete ColorSchemes[0];
	}
	while (TeamTypes.Count()) {
		delete TeamTypes[0];
	}
	while (TaskForces.Count()) {
		delete TaskForces[0];
	}
	while (ScriptTypes.Count()) {
		delete ScriptTypes[0];
	}
	while (OverlayTypes.Count()) {
		delete OverlayTypes[0];
	}
	while (SmudgeTypes.Count()) {
		delete SmudgeTypes[0];
	}
	while (TerrainTypes.Count()) {
		delete TerrainTypes[0];
	}
	while (InfantryTypes.Count()) {
		delete InfantryTypes[0];
	}
	while (UnitTypes.Count()) {
		delete UnitTypes[0];
	}
	while (AircraftTypes.Count()) {
		delete AircraftTypes[0];
	}
	while (BulletTypes.Count()) {
		delete BulletTypes[0];
	}
	while (BuildingTypes.Count()) {
		delete BuildingTypes[0];
	}
	while (SuperWeaponTypes.Count()) {
		delete SuperWeaponTypes[0];
	}
	while (AnimTypes.Count()) {
		delete AnimTypes[0];
	}
	while (Weapons.Count()) {
		delete Weapons[0];
	}
	while (::Warheads.Count()) {
		delete ::Warheads[0];
	}
	Clear_Armor_Types();
	Clear_Shield_Types();
	Clear_Effect_Types();
	Clear_Laser_Trail_Types();
	Clear_Object_Display_Types();
	while (VoxelAnimTypes.Count()) {
		delete VoxelAnimTypes[0];
	}
	while (ParticleTypes.Count()) {
		delete ParticleTypes[0];
	}
	while (ParticleSystemTypes.Count()) {
		delete ParticleSystemTypes[0];
	}
	while (::Houses.Count()) {
		delete ::Houses[0];
	}
	while (HouseTypes.Count()) {
		delete HouseTypes[0];
	}

	WebbedInfantry = NULL;
	PrerequisiteGDIFactory.Clear();
	PrerequisiteNodFactory.Clear();
	GenericPrerequisites.clear();
	AITargetTypeLists.clear();
	AIScriptLists.clear();

	Load_Art_INI();

	if (Addon_Enabled(ADDON_FIRESTORM) == true) {
		CCFileClass artfsfile(DeploymentConfig.ArtExpansionFile.c_str());
		if (artfsfile.Is_Available() == true) {
			ArtINI.Load(artfsfile, false);
		}
	}
	Load_Mod_Overlays(ModOverlayType::ART, ArtINI);

	Heap_Maximums(ini);
	Addition(ini);

	CCFileClass langfile(DeploymentConfig.LanguageRulesFile.c_str());
	if (langfile.Is_Available() == true) {
		CCINIClass langini;
		if (langini.Load(langfile, true) > 1) {
			return;
		}
		Drop_Stock_CraterLevel(langini);
		DebugString("Processing LangRule.ini\n");
		Addition(langini);
	}

	if (Addon_Enabled(ADDON_FIRESTORM) == true) {
		Addition(FSRuleINI);
	}

	CCFileClass langfsfile(DeploymentConfig.LanguageRulesExpansionFile.c_str());
	if (langfsfile.Is_Available() == true) {
		CCINIClass langfsini;
		langfsini.Load(langfsfile, false);
		Drop_Stock_CraterLevel(langfsini);
		Addition(langfsini);
	}

	// A pass over an empty database still walks every type heap, so the section counts keep
	// that cost off a deployment that ships neither file.
	if (Session.Type != GAME_NORMAL) {
		if (MPRuleINI.Section_Count() > 0) {
			DebugString("Processing %s\n", DeploymentConfig.MultiplayerRulesFile.c_str());
			Addition(MPRuleINI);
		}

		if (Addon_Enabled(ADDON_FIRESTORM) == true && FSMPRuleINI.Section_Count() > 0) {
			DebugString("Processing %s\n", DeploymentConfig.MultiplayerRulesExpansionFile.c_str());
			Addition(FSMPRuleINI);
		}

		// The game mode's own file, such as MPDuelMD.ini, is read as rules over everything above (RulesClass::Init, 0x6686C0).
		if (MPMode_Has_Current() && !MPMode_Current().RulesOverride.empty()) {
			CCFileClass modefile(MPMode_Current().RulesOverride.c_str());
			if (modefile.Is_Available()) {
				CCINIClass modeini;
				modeini.Load(modefile, false);
				DebugString("Processing %s\n", MPMode_Current().RulesOverride.c_str());
				Addition(modeini);
			}
		}
	}
}


/// <summary>
/// How far each type list had been read when RulesClass::Objects finished with it.
/// Objects reads the lists one after another, so a type first named by a later list or by a rule
/// key read after Objects (a DeathWeapon, the nuke projectile) is created behind its list's read.
/// </summary>
struct TypeReadMarks
{
	int SuperWeapons;
	int Anims;
	int Buildings;
	int Aircraft;
	int Units;
	int Infantry;
	int Weapons;
	int Bullets;
	int Warheads;
	int Terrains;
	int Smudges;
	int Overlays;
	int Particles;
	int ParticleSystems;
	int VoxelAnims;
	int Tiberiums;
};
static TypeReadMarks TypeMarks;


/// <summary>
/// Whether the INI changes the tiberium type.
/// gamemd reads a type only from an INI whose [Tiberiums] section lists it (TiberiumClass::Process, 0x721D10), so a map
/// without that section never changes one. With Phobos rules the type's own section is enough.
/// </summary>
static bool Tiberium_Is_Changed(CCINIClass const & ini, TiberiumClass const * tiberium)
{
	if (Are_Phobos_Rules() && ini.Is_Present(tiberium->Name())) {
		return(true);
	}
	static char const * const TIBERIUMS = "Tiberiums";
	char buffer[32];
	int count = ini.Entry_Count(TIBERIUMS);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(TIBERIUMS, ini.Get_Entry(TIBERIUMS, i), "", buffer, sizeof(buffer)) && stricmp(buffer, tiberium->Name()) == 0) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Reads the types of one list that were created after the mark, and moves the mark to the end.
/// </summary>
/// <returns>The number of types read.</returns>
template<class LIST>
static int Read_Types_From(LIST & list, int & mark, CCINIClass const & ini)
{
	int read = 0;
	for (; mark < list.Count(); mark++) {
		if constexpr (std::is_same_v<LIST, DynamicVectorClass<TiberiumClass *>>) {
			if (!Tiberium_Is_Changed(ini, list[mark])) {
				continue;
			}
		}
		if (ini.Is_Present(list[mark]->Name())) {
			DebugString("Rules: [%s] was created after its list was read; reading its section now.\n", list[mark]->Name());
		}
		list[mark]->Read_INI(ini);
		read++;
	}
	return(read);
}


/// <summary>
/// Reads the section of every type created after its list was read.
/// A type that only a rule key names (a DeathWeapon, a special weapon's projectile) is created after
/// its list's read pass, so without this it would keep its defaults and its section would be ignored.
/// Reading a type can create another, so the lists are read again until none grows.
/// [General] ReadLateTypes=no turns this off. gamemd (RulesClass::Read_File, 0x668A40) never reads such a type;
/// its weapon is left with no projectile and crashes the first time it is used.
/// </summary>
static void Read_Late_Types(CCINIClass const & ini)
{
	for (int read = 1; read > 0; ) {
		read = Read_Types_From(SuperWeaponTypes, TypeMarks.SuperWeapons, ini);
		read += Read_Types_From(AnimTypes, TypeMarks.Anims, ArtINI);
		read += Read_Types_From(BuildingTypes, TypeMarks.Buildings, ini);
		read += Read_Types_From(AircraftTypes, TypeMarks.Aircraft, ini);
		read += Read_Types_From(UnitTypes, TypeMarks.Units, ini);
		read += Read_Types_From(InfantryTypes, TypeMarks.Infantry, ini);
		read += Read_Types_From(Weapons, TypeMarks.Weapons, ini);
		read += Read_Types_From(BulletTypes, TypeMarks.Bullets, ini);
		read += Read_Types_From(::Warheads, TypeMarks.Warheads, ini);
		read += Read_Types_From(TerrainTypes, TypeMarks.Terrains, ini);
		read += Read_Types_From(SmudgeTypes, TypeMarks.Smudges, ini);
		read += Read_Types_From(OverlayTypes, TypeMarks.Overlays, ini);
		read += Read_Types_From(ParticleTypes, TypeMarks.Particles, ini);
		read += Read_Types_From(ParticleSystemTypes, TypeMarks.ParticleSystems, ini);
		read += Read_Types_From(VoxelAnimTypes, TypeMarks.VoxelAnims, ini);
		read += Read_Types_From(Tiberiums, TypeMarks.Tiberiums, ini);
	}
}


/// <summary>
/// Reads a number the original keeps in single precision. Yuri's Revenge cuts the value off there, so .2 becomes a little
/// less than .2, while Mental Omega's Ares rules hold the nearest value.
/// </summary>
/// <returns>float; The entry's value, or defvalue when it is missing or not a number.</returns>
float Read_Rules_Single(CCINIClass const & ini, char const * section, char const * entry, float defvalue)
{
	if (Are_Ares_Rules()) {
		return(static_cast<float>(ini.Get_Float(section, entry, defvalue)));
	}
	return(Truncate_To_Single(ini.Get_Double(section, entry, defvalue)));
}


/***********************************************************************************************
 * RulesClass::Process -- Fetch the bulk of the rule data from the control file.               *
 *                                                                                             *
 *    This routine will fetch the rule data from the control file.                             *
 *                                                                                             *
 * INPUT:   file  -- Reference to the rule file to process.                                    *
 *                                                                                             *
 * OUTPUT:  bool; Was the rule file processed?                                                 *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/17/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool RulesClass::Addition(CCINIClass const & ini)
{
	BStart(BENCH_RULES);

	PhobosGeneral.Read_Kind(ini);

	// Declared armor types and shield types come first, so warheads and objects can name them.
	Read_Armor_Types(ini);
	Declare_Shield_Types(ini);
	Declare_Effect_Types(ini);
	Declare_Laser_Trail_Types(ArtINI);
	Declare_Object_Display_Types(ini);

	// Named cursors come before the superweapons that choose them.
	MouseClass::Read_Cursors(ini);

	Color_Schemes(ini);
	Do_HouseTypes(ini);
	Do_Sides(ini);
	Do_OverlayTypes(ini);
	Do_WeaponTypes(ini);
	Do_SuperWeaponTypes(ini);
	Do_WarheadTypes(ini);
	Do_SmudgeTypes(ini);
	Do_TerrainTypes(ini);
	Do_BuildingTypes(ini);
	Do_VehicleTypes(ini);
	Do_AircraftTypes(ini);
	Do_InfantryTypes(ini);
	Do_AnimTypes(ini);
	Do_VoxelAnimTypes(ini);
	Do_ParticleTypes(ini);
	Do_ParticleSystemTypes(ini);
	Do_Tiberiums(ini);

	Jumpjet_Controls(ini);
	MPlayer(ini);
	AI(ini);
	Global_Controls(ini);
	Powerups(ini);
	Land_Types(ini);
	IQ(ini);

	General(ini);
	PhobosGeneral.Read_Before_Types(ini);
	Generic_Prerequisites(ini);
	Team_Script_Lists(ini);
	Objects(ini);
	Difficulty(ini);
	Crate_Rules(ini);
	Combat_Damage(ini);
	Audio_Visual_Rules(ini);
	Special_Weapons(ini);
	Radiation(ini);
	Elevation_Model(ini);
	PhobosKeys.Read(ini);
	TerrainKeys.Read(ini);
	InterfaceKeys.Read(ini);
	KeyTable::Read(ObjectDisplay, ini, "AudioVisual");
	KeyTable::Read(DrawGeneral, ini, "General");
	KeyTable::Read(DrawVisuals, ini, "AudioVisual");
	TechnoKeys->Read(ini);
	RadiationKinds.Read(ini);
	WarheadDefault.Read(ini);
	AnimDefault.Read(ini);
	PhobosGeneral.Read(ini);
	UnitDefault.Read(ini);

	// A shield type's keys can name animations and weapons, so it is read after the object types and before the late types.
	Read_Shield_Types(ini);
	Read_Effect_Types(ini);
	Read_Laser_Trail_Types(ArtINI);
	Read_Object_Display_Types(ini);

	// Combat_Damage and the sections after Objects can create types after the read loops in Objects. They are read unless
	// ReadLateTypes=no keeps them at their defaults, as gamemd does; a weapon that still names no projectile takes the default one.
	if (IsReadLateTypes) {
		Read_Late_Types(ini);
	} else {
		// TiberiumClass::Process runs at the end of gamemd's rules read.
		Read_Types_From(Tiberiums, TypeMarks.Tiberiums, ini);
	}
	for (int windex = 0; windex < Weapons.Count(); windex++) {
		Weapons[windex]->Ensure_Defaults();
		Weapons[windex]->Init_Max_Speed();
	}

	BEnd(BENCH_RULES);

	return(true);
}


/// <summary>
/// Reads the Ares [GlobalControls] keys that change how computer houses produce. A section without a key keeps its value.
/// </summary>
/// <returns>bool; Was a [GlobalControls] section found?</returns>
bool RulesClass::Global_Controls(CCINIClass const & ini)
{
	static char const * const GLOBALCONTROLS = "GlobalControls";
	if (!ini.Is_Present(GLOBALCONTROLS)) {
		return(false);
	}

	IsAllowParallelAIQueues = ini.Get_Bool(GLOBALCONTROLS, "AllowParallelAIQueues", IsAllowParallelAIQueues);
	IsDebugKeysEnabled = ini.Get_Bool(GLOBALCONTROLS, "DebugKeysEnabled", IsDebugKeysEnabled);
	if (ini.Is_Present(GLOBALCONTROLS, "AllowBypassBuildLimit")) {
		IsBypassBuildLimitSet = true;
		std::vector<std::string> const values = Split_List(ini.Get_String(GLOBALCONTROLS, "AllowBypassBuildLimit"), ',', TRIM_SPACE_TAB, false);
		for (int index = 0; index < DIFF_COUNT; index++) {
			// Ares names the entries easy, medium and hard; they are taken in the order of the other difficulty lists. A missing entry is no.
			AllowBypassBuildLimit[index] = index < (int)values.size() && !values[index].empty() && std::strchr("YyTt1", values[index][0]) != nullptr;
		}
	}
	return(true);
}


/// <summary>
/// Fetches the special weapon control values.
/// These are the warheads, projectiles and animations the nuclear missile and the EM pulse
/// are built from. Every warhead in the game is given a chance to reread itself here as
/// well, since the special weapons can redefine what the ordinary ones do.
/// </summary>
/// <returns>bool; Was a special weapons section found in the control file?</returns>
bool RulesClass::Special_Weapons(CCINIClass const & ini)
{
	static char const * const SPECIALWEAPONS = "SpecialWeapons";
	if (ini.Is_Present(SPECIALWEAPONS)) {
		HSBuilding = TGet_TypeList<BuildingTypeClass>(ini, SPECIALWEAPONS, "HSBuilding", HSBuilding);
		NukeWarhead = TGet_Class(ini, SPECIALWEAPONS, "NukeWarhead", NukeWarhead);
		NukeProjectile = TGet_Class(ini, SPECIALWEAPONS, "NukeProjectile", NukeProjectile);
		NukeDown = TGet_Class(ini, SPECIALWEAPONS, "NukeDown", NukeDown);
		EMPulseWarhead = TGet_Class(ini, SPECIALWEAPONS, "EMPulseWarhead", EMPulseWarhead);
		EMPulseProjectile = TGet_Class(ini, SPECIALWEAPONS, "EMPulseProjectile", EMPulseProjectile);
		MutateWarhead = TGet_Class(ini, SPECIALWEAPONS, "MutateWarhead", MutateWarhead);
		MutateExplosionWarhead = TGet_Class(ini, SPECIALWEAPONS, "MutateExplosionWarhead", MutateExplosionWarhead);
		for (int i = 0; i < ::Warheads.Count(); i++) {
			::Warheads[i]->Read_INI(ini);
		}
		return(true);
	}
	return(false);
}


/// <summary>
/// Fetches the audio and visual control values.
/// This is the catch-all section for presentation -- the sounds the interface plays, the
/// animations attached to smoke, fire, parachutes and drop pods, the shroud and fog rates,
/// and the extra lighting the various object kinds are drawn with.
/// </summary>
/// <returns>bool; Was an audio visual section found in the control file?</returns>
bool RulesClass::Audio_Visual_Rules(CCINIClass const & ini)
{
	static char const * const AUDIOVISUAL = "AudioVisual";
	// Yuri's Revenge moved these animations to [General]; a [General] entry overrides the [AudioVisual] one.
	static char const * const YR_GENERAL = "General";

	// The superweapon sidebar's hotkey switches sit in their own section but belong with its other keys.
	IsSuperBarKeys = ini.Get_Bool("GlobalControls", "SuperWeaponSidebarKeysEnabled", IsSuperBarKeys);
	IsSuperBarToggleKey = ini.Get_Bool("GlobalControls", "ToggleSuperWeaponSidebarKeyEnabled", IsSuperBarToggleKey);
	IsPowerDeltaForced = ini.Get_Bool("Sidebar", "PowerDelta.Force", IsPowerDeltaForced);
	IsHarvesterCounterForced = ini.Get_Bool("Sidebar", "HarvesterCounter.Force", IsHarvesterCounterForced);
	if (ini.Is_Present("Sidebar", "SupportPowersTab")) {
		SupportPowersTabForce = Force_Choice(ini.Get_String("Sidebar", "SupportPowersTab", ""));
	}
	if (ini.Is_Present("Sidebar", "CameoLabelPlates")) {
		CameoLabelPlatesForce = Force_Choice(ini.Get_String("Sidebar", "CameoLabelPlates", ""));
	}
	WeaponDefault.Read_Audio_Visual(ini, AUDIOVISUAL);
	if (ini.Is_Present(AUDIOVISUAL, "AirstrikeRechargeCue")) {
		AirstrikeRechargeCueForce = Force_Choice(ini.Get_String(AUDIOVISUAL, "AirstrikeRechargeCue", ""));
	}
	if (ini.Is_Present(AUDIOVISUAL, "KeepMoviesPlaying")) {
		KeepMoviesPlayingForce = Force_Choice(ini.Get_String(AUDIOVISUAL, "KeepMoviesPlaying", ""));
	}
	if (ini.Is_Present(AUDIOVISUAL, "EffectsOverBuildings")) {
		EffectsOverBuildingsForce = Force_Choice(ini.Get_String(AUDIOVISUAL, "EffectsOverBuildings", ""));
	}
	if (ini.Is_Present(AUDIOVISUAL, "BlockedPlacementCross")) {
		BlockedPlacementCrossForce = Force_Choice(ini.Get_String(AUDIOVISUAL, "BlockedPlacementCross", ""));
	}
	if (ini.Is_Present(AUDIOVISUAL)) {
		IsSuperBarAllowByDefault = ini.Get_Bool(AUDIOVISUAL, "SuperWeaponSidebar.AllowByDefault", IsSuperBarAllowByDefault);
		UnloadingHarvester = TGet_Class(ini, AUDIOVISUAL, "UnloadingHarvester", UnloadingHarvester);
		IsBountyDisplay = ini.Get_Bool(AUDIOVISUAL, "BountyDisplay", IsBountyDisplay);
		DisplayCreditsDelay = ini.Get_Float(AUDIOVISUAL, "DisplayCreditsDelay", DisplayCreditsDelay);
		PoseDir = (Dir256)ini.Get_Int(AUDIOVISUAL, "PoseDir", PoseDir);
		DeployDir = (Dir256)((ini.Get_Int(AUDIOVISUAL, "DeployDir", DeployDir >> 5) << 5) & 0xFF);
		DropPodPuff = TGet_Class(ini, AUDIOVISUAL, "DropPodPuff", DropPodPuff);
		WaypointAnimationSpeed = ini.Get_Int(AUDIOVISUAL, "WaypointAnimationSpeed", WaypointAnimationSpeed);
		BarrelExplode = TGet_Class(ini, AUDIOVISUAL, "BarrelExplode", BarrelExplode);
		BarrelExplode = TGet_Class(ini, YR_GENERAL, "BarrelExplode", BarrelExplode);
		BarrelDebris = TGet_TypeList<VoxelAnimTypeClass>(ini, AUDIOVISUAL, "BarrelDebris", BarrelDebris);
		BarrelDebris = TGet_TypeList<VoxelAnimTypeClass>(ini, YR_GENERAL, "BarrelDebris", BarrelDebris);
		BarrelParticle = TGet_Class(ini, AUDIOVISUAL, "BarrelParticle", BarrelParticle);
		BarrelParticle = TGet_Class(ini, YR_GENERAL, "BarrelParticle", BarrelParticle);
		Wake = TGet_Class(ini, AUDIOVISUAL, "Wake", Wake);
		// Yuri's Revenge keeps Wake under [General]; that entry wins when both are present.
		Wake = TGet_Class(ini, YR_GENERAL, "Wake", Wake);
		OreTwinkle = TGet_Class(ini, YR_GENERAL, "OreTwinkle", OreTwinkle);
		WeaponNullifyAnim = TGet_Class(ini, YR_GENERAL, "WeaponNullifyAnim", WeaponNullifyAnim);
		OreTwinkleChance = ini.Get_Int(AUDIOVISUAL, "OreTwinkleChance", OreTwinkleChance);
		FlamingInfantry = TGet_Class(ini, AUDIOVISUAL, "FlamingInfantry", FlamingInfantry);
		FlamingInfantry = TGet_Class(ini, YR_GENERAL, "FlamingInfantry", FlamingInfantry);
		VeinAttack = TGet_Class(ini, AUDIOVISUAL, "VeinAttack", VeinAttack);
		DropPod = TGet_TypeList<AnimTypeClass>(ini, AUDIOVISUAL, "DropPod", DropPod);
		DropPod = TGet_TypeList<AnimTypeClass>(ini, YR_GENERAL, "DropPod", DropPod);
		DigSound = ini.Get_VocType(AUDIOVISUAL, "DigSound", DigSound);
		Dig = TGet_Class(ini, AUDIOVISUAL, "Dig", Dig);
		IonBlast = TGet_Class(ini, AUDIOVISUAL, "IonBlast", IonBlast);
		IonBlast = TGet_Class(ini, YR_GENERAL, "IonBlast", IonBlast);
		IonBeam = TGet_Class(ini, AUDIOVISUAL, "IonBeam", IonBeam);
		IonBeam = TGet_Class(ini, YR_GENERAL, "IonBeam", IonBeam);
		InfantryExplode = TGet_Class(ini, AUDIOVISUAL, "InfantryExplode", InfantryExplode);
		InfantryExplode = TGet_Class(ini, YR_GENERAL, "InfantryExplode", InfantryExplode);
		InfantryHeadPop = TGet_Class(ini, AUDIOVISUAL, "InfantryHeadPop", InfantryHeadPop);
		InfantryHeadPop = TGet_Class(ini, YR_GENERAL, "InfantryHeadPop", InfantryHeadPop);
		InfantryNuked = TGet_Class(ini, AUDIOVISUAL, "InfantryNuked", InfantryNuked);
		InfantryNuked = TGet_Class(ini, YR_GENERAL, "InfantryNuked", InfantryNuked);
		InfantryVirus = TGet_Class(ini, AUDIOVISUAL, "InfantryVirus", InfantryVirus);
		InfantryVirus = TGet_Class(ini, YR_GENERAL, "InfantryVirus", InfantryVirus);
		InfantryMutate = TGet_Class(ini, AUDIOVISUAL, "InfantryMutate", InfantryMutate);
		InfantryBrute = TGet_Class(ini, AUDIOVISUAL, "InfantryBrute", InfantryBrute);
		InfantryElectrocuted = TGet_Class(ini, AUDIOVISUAL, "InfantryElectrocuted", InfantryElectrocuted);
		AtmosphereEntry = TGet_Class(ini, AUDIOVISUAL, "AtmosphereEntry", AtmosphereEntry);
		GateUpSound = ini.Get_VocType(AUDIOVISUAL, "GateUp", GateUpSound);
		SpySatActivationSound = ini.Get_VocType(AUDIOVISUAL, "SpySatActivationSound", SpySatActivationSound);
		SpySatDeactivationSound = ini.Get_VocType(AUDIOVISUAL, "SpySatDeactivationSound", SpySatDeactivationSound);
		EnterGrinderSound = ini.Get_VocType(AUDIOVISUAL, "EnterGrinderSound", EnterGrinderSound);
		// Accepted from Yuri's Revenge rules, but nothing plays it.
		ini.Get_VocType(AUDIOVISUAL, "LeaveGrinderSound", VOC_NONE);
		GateDownSound = ini.Get_VocType(AUDIOVISUAL, "GateDown", GateDownSound);
		IsShroudGrow = ini.Get_Bool(AUDIOVISUAL, "ShroudGrow", IsShroudGrow);
		ScrollMultiplier = ini.Get_Float(AUDIOVISUAL, "ScrollMultiplier", ScrollMultiplier);
		DirectRockingCoefficient = ini.Get_Float(AUDIOVISUAL, "DirectRockingCoefficient", DirectRockingCoefficient);
		FallBackCoefficient = (float)ini.Get_Float(AUDIOVISUAL, "FallBackCoefficient", FallBackCoefficient);
		VoxelSpecularStrength = ini.Get_Float(AUDIOVISUAL, "VoxelSpecularStrength", VoxelSpecularStrength);
		VoxelShadeScale = ini.Get_Float(AUDIOVISUAL, "VoxelShadeScale", VoxelShadeScale);
		VoxelSpecularFromView = ini.Get_Bool(AUDIOVISUAL, "VoxelSpecularFromView", VoxelSpecularFromView);
		ShakeScreen = ini.Get_Int(AUDIOVISUAL, "ShakeScreen", ShakeScreen);
		CloakSound = ini.Get_VocType(AUDIOVISUAL, "CloakSound", CloakSound);
		if (ini.Is_Present(AUDIOVISUAL, "DecloakSound")) {
			DecloakSound = ini.Get_VocType(AUDIOVISUAL, "DecloakSound", DecloakSound);
			IsDecloakSoundSet = true;
		}
		SellSound = ini.Get_VocType(AUDIOVISUAL, "SellSound", SellSound);
		GameClosed = ini.Get_VocType(AUDIOVISUAL, "GameClosed", GameClosed);
		IncomingMessage = ini.Get_VocType(AUDIOVISUAL, "IncomingMessage", IncomingMessage);
		SystemError = ini.Get_VocType(AUDIOVISUAL, "SystemError", SystemError);
		OptionsChanged = ini.Get_VocType(AUDIOVISUAL, "OptionsChanged", OptionsChanged);
		GameForming = ini.Get_VocType(AUDIOVISUAL, "GameForming", GameForming);
		PlayerLeft = ini.Get_VocType(AUDIOVISUAL, "PlayerLeft", PlayerLeft);
		PlayerJoined = ini.Get_VocType(AUDIOVISUAL, "PlayerJoined", PlayerJoined);
		Construction = ini.Get_VocType(AUDIOVISUAL, "Construction", Construction);
		CreditTicks = ini.Get_VocType_List(ini, AUDIOVISUAL, "CreditTicks", CreditTicks);
		// CrumbleSound is the Tiberian Sun name of this key; Yuri's Revenge reads BuildingDieSound.
		BuildingDieSound = ini.Get_VocType(AUDIOVISUAL, "CrumbleSound", BuildingDieSound);
		BuildingDieSound = ini.Get_VocType(AUDIOVISUAL, "BuildingDieSound", BuildingDieSound);
		BuildingSlam = ini.Get_VocType(AUDIOVISUAL, "BuildingSlam", BuildingSlam);
		RadarOn = ini.Get_VocType(AUDIOVISUAL, "RadarOn", RadarOn);
		RadarOff = ini.Get_VocType(AUDIOVISUAL, "RadarOff", RadarOff);
		ScoldSound = ini.Get_VocType(AUDIOVISUAL, "ScoldSound", ScoldSound);
		GUIMainButtonSound = ini.Get_VocType(AUDIOVISUAL, "GUIMainButtonSound", GUIMainButtonSound);
		BaseUnderAttackSound = ini.Get_VocType(AUDIOVISUAL, "BaseUnderAttackSound", BaseUnderAttackSound);
		GUITabSound = ini.Get_VocType(AUDIOVISUAL, "GUITabSound", GUITabSound);
		GUIBuildSound = ini.Get_VocType(AUDIOVISUAL, "GUIBuildSound", GUIBuildSound);
		TeslaCharge = ini.Get_VocType(AUDIOVISUAL, "TeslaCharge", TeslaCharge);
		TeslaZap = ini.Get_VocType(AUDIOVISUAL, "TeslaZap", TeslaZap);
		BlowupSound = ini.Get_VocType(AUDIOVISUAL, "BlowupSound", BlowupSound);
		ChuteSound = ini.Get_VocType(AUDIOVISUAL, "ChuteSound", ChuteSound);
		GenericClick = ini.Get_VocType(AUDIOVISUAL, "GenericClick", GenericClick);
		GenericBeep = ini.Get_VocType(AUDIOVISUAL, "GenericBeep", GenericBeep);
		StartPlanningModeSound = ini.Get_VocType(AUDIOVISUAL, "StartPlanningModeSound", StartPlanningModeSound);
		EndPlanningModeSound = ini.Get_VocType(AUDIOVISUAL, "EndPlanningModeSound", EndPlanningModeSound);
		PlaceBeaconSound = ini.Get_VocType(AUDIOVISUAL, "PlaceBeaconSound", PlaceBeaconSound);
		AddPlanningModeCommandSound = ini.Get_VocType(AUDIOVISUAL, "AddPlanningModeCommandSound", AddPlanningModeCommandSound);
		BuildingDrop = ini.Get_VocType(AUDIOVISUAL, "BuildingDrop", BuildingDrop);
		BunkerWallsUpSound = ini.Get_VocType(AUDIOVISUAL, "BunkerWallsUpSound", BunkerWallsUpSound);
		BunkerWallsDownSound = ini.Get_VocType(AUDIOVISUAL, "BunkerWallsDownSound", BunkerWallsDownSound);
		EnterBioReactorSound = ini.Get_VocType(AUDIOVISUAL, "EnterBioReactorSound", EnterBioReactorSound);
		LeaveBioReactorSound = ini.Get_VocType(AUDIOVISUAL, "LeaveBioReactorSound", LeaveBioReactorSound);
		StopSound = ini.Get_VocType(AUDIOVISUAL, "StopSound", StopSound);
		GuardSound = ini.Get_VocType(AUDIOVISUAL, "GuardSound", GuardSound);
		UpgradeVeteranSound = ini.Get_VocType(AUDIOVISUAL, "UpgradeVeteranSound", UpgradeVeteranSound);
		UpgradeEliteSound = ini.Get_VocType(AUDIOVISUAL, "UpgradeEliteSound", UpgradeEliteSound);
		EliteFlashTimer = ini.Get_Int(AUDIOVISUAL, "EliteFlashTimer", EliteFlashTimer);
		VeteranFlashTimer = ini.Get_Int(AUDIOVISUAL, "VeteranFlashTimer", VeteranFlashTimer);
		IsIronCurtainFlash = ini.Get_Bool(AUDIOVISUAL, "IronCurtainFlash", IsIronCurtainFlash);
		DetailMinFrameRateNormal = ini.Get_Int(AUDIOVISUAL, "DetailMinFrameRateNormal", DetailMinFrameRateNormal);
		DetailBufferZoneWidth = ini.Get_Int(AUDIOVISUAL, "DetailBufferZoneWidth", DetailBufferZoneWidth);
		BuildingGarrisonedSound = ini.Get_VocType(AUDIOVISUAL, "BuildingGarrisonedSound", BuildingGarrisonedSound);
		BuildingAbandonedSound = ini.Get_VocType(AUDIOVISUAL, "BuildingAbandonedSound", BuildingAbandonedSound);
		BuildingRepairedSound = ini.Get_VocType(AUDIOVISUAL, "BuildingRepairedSound", BuildingRepairedSound);
		ScatterSound = ini.Get_VocType(AUDIOVISUAL, "ScatterSound", ScatterSound);
		DeploySound = ini.Get_VocType(AUDIOVISUAL, "DeploySound", DeploySound);
		CheerSound = ini.Get_VocType(AUDIOVISUAL, "CheerSound", CheerSound);
		LightningSound = ini.Get_VocType(AUDIOVISUAL, "LightningSound", LightningSound);
		SinkingSound = ini.Get_VocType(AUDIOVISUAL, "SinkingSound", SinkingSound);
		RepairBridgeSound = ini.Get_VocType(AUDIOVISUAL, "RepairBridgeSound", RepairBridgeSound);
		VoiceIFVRepair = ini.Get_VocType(AUDIOVISUAL, "VoiceIFVRepair", VoiceIFVRepair);
		LightningSounds = ini.Get_VocType_List(ini, AUDIOVISUAL, "LightningSounds", LightningSounds);
		StormSound = ini.Get_VocType(AUDIOVISUAL, "StormSound", StormSound);
		PsychicRevealActivateSound = ini.Get_VocType(AUDIOVISUAL, "PsychicRevealActivateSound", PsychicRevealActivateSound);
		GeneticMutatorActivateSound = ini.Get_VocType(AUDIOVISUAL, "GeneticMutatorActivateSound", GeneticMutatorActivateSound);
		PsychicDominatorActivateSound = ini.Get_VocType(AUDIOVISUAL, "PsychicDominatorActivateSound", PsychicDominatorActivateSound);
		ChronoInSound = ini.Get_VocType(AUDIOVISUAL, "ChronoInSound", ChronoInSound);
		YuriMindControlSound = ini.Get_VocType(AUDIOVISUAL, "YuriMindControlSound", YuriMindControlSound);
		CreateUnitSound = ini.Get_VocType(AUDIOVISUAL, "CreateUnitSound", CreateUnitSound);
		CreateInfantrySound = ini.Get_VocType(AUDIOVISUAL, "CreateInfantrySound", CreateInfantrySound);
		CreateAircraftSound = ini.Get_VocType(AUDIOVISUAL, "CreateAircraftSound", CreateAircraftSound);
		ImpactLandSound = ini.Get_VocType(AUDIOVISUAL, "ImpactLandSound", ImpactLandSound);
		ImpactWaterSound = ini.Get_VocType(AUDIOVISUAL, "ImpactWaterSound", ImpactWaterSound);
		BuildingDamageSound = ini.Get_VocType(AUDIOVISUAL, "BuildingDamageSound", BuildingDamageSound);
		DiskLaserChargeUp = ini.Get_VocType(AUDIOVISUAL, "DiskLaserChargeUp", DiskLaserChargeUp);
		AirstrikeAttackVoice = ini.Get_VocType(AUDIOVISUAL, "AirstrikeAttackVoice", AirstrikeAttackVoice);
		AirstrikeAbortSound = ini.Get_VocType(AUDIOVISUAL, "AirstrikeAbortSound", AirstrikeAbortSound);
		SlavesFreeSound = ini.Get_VocType(AUDIOVISUAL, "SlavesFreeSound", SlavesFreeSound);
		CrateMoneySound = ini.Get_VocType(AUDIOVISUAL, "CrateMoneySound", CrateMoneySound);
		CrateRevealSound = ini.Get_VocType(AUDIOVISUAL, "CrateRevealSound", CrateRevealSound);
		CrateFireSound = ini.Get_VocType(AUDIOVISUAL, "CrateFireSound", CrateFireSound);
		CrateArmourSound = ini.Get_VocType(AUDIOVISUAL, "CrateArmourSound", CrateArmourSound);
		CrateSpeedSound = ini.Get_VocType(AUDIOVISUAL, "CrateSpeedSound", CrateSpeedSound);
		CrateUnitSound = ini.Get_VocType(AUDIOVISUAL, "CrateUnitSound", CrateUnitSound);
		CratePromoteSound = ini.Get_VocType(AUDIOVISUAL, "CratePromoteSound", CratePromoteSound);
		ChronoBeamColor = ini.Get_RGBClass(AUDIOVISUAL, "ChronoBeamColor", ChronoBeamColor);
		LineTrailColorOverride = ini.Get_RGBClass(AUDIOVISUAL, "LineTrailColorOverride", LineTrailColorOverride);
		LaserTargetColor = ini.Get_Int(AUDIOVISUAL, "LaserTargetColor", LaserTargetColor);
		IronCurtainColor = ini.Get_Int(AUDIOVISUAL, "IronCurtainColor", IronCurtainColor);
		ForceShieldColor = ini.Get_Int(AUDIOVISUAL, "ForceShieldColor", ForceShieldColor);
		BerserkColor = ini.Get_Int(AUDIOVISUAL, "BerserkColor", BerserkColor);
		ColorAdd.clear();
		for (int i = 0; i < ini.Entry_Count("ColorAdd"); i++) {
			ColorAdd.push_back(ini.Get_RGBClass("ColorAdd", ini.Get_Entry("ColorAdd", i), RGBClass(0, 0, 0)));
		}
		BombTickingSound = ini.Get_VocType(AUDIOVISUAL, "BombTickingSound", BombTickingSound);
		BombAttachSound = ini.Get_VocType(AUDIOVISUAL, "BombAttachSound", BombAttachSound);
		MindClearedSound = ini.Get_VocType(AUDIOVISUAL, "MindClearedSound", MindClearedSound);
		IsRemoveMindControlSilent = ini.Get_Bool(AUDIOVISUAL, "RemoveMindControl.Silent", IsRemoveMindControlSilent);
		DisplayIncome.Read(ini, AUDIOVISUAL, "DisplayIncome");
		DisplayIncomeDelay = std::max(1, ini.Get_Int(AUDIOVISUAL, "DisplayIncome.Delay", DisplayIncomeDelay));
		IsDisplayIncomeAllowAI = ini.Get_Bool(AUDIOVISUAL, "DisplayIncome.AllowAI", IsDisplayIncomeAllowAI);
		DrainMoneyDisplay.Read(ini, AUDIOVISUAL, "DrainMoneyDisplay");
		IsDrainMoneyDisplayOnTarget = ini.Get_Bool(AUDIOVISUAL, "DrainMoneyDisplay.OnTarget", IsDrainMoneyDisplayOnTarget);
		IsDrainMoneyDisplayOnTargetUseDisplayIncome = ini.Get_Bool(AUDIOVISUAL, "DrainMoneyDisplay.OnTarget.UseDisplayIncome", IsDrainMoneyDisplayOnTargetUseDisplayIncome);
		IsCombatAlert = ini.Get_Bool(AUDIOVISUAL, "CombatAlert", IsCombatAlert);
		if (ini.Is_Present(AUDIOVISUAL, "CombatAlert.Default")) {
			CombatAlertDefault = ini.Get_Bool(AUDIOVISUAL, "CombatAlert.Default", true) ? 1 : 0;
		}
		IsCombatAlertIgnoreBuilding = ini.Get_Bool(AUDIOVISUAL, "CombatAlert.IgnoreBuilding", IsCombatAlertIgnoreBuilding);
		IsCombatAlertSuppressIfInScreen = ini.Get_Bool(AUDIOVISUAL, "CombatAlert.SuppressIfInScreen", IsCombatAlertSuppressIfInScreen);
		CombatAlertInterval = ini.Get_Int(AUDIOVISUAL, "CombatAlert.Interval", CombatAlertInterval);
		IsCombatAlertSuppressIfAllyDamage = ini.Get_Bool(AUDIOVISUAL, "CombatAlert.SuppressIfAllyDamage", IsCombatAlertSuppressIfAllyDamage);
		IsCombatAlertMakeAVoice = ini.Get_Bool(AUDIOVISUAL, "CombatAlert.MakeAVoice", IsCombatAlertMakeAVoice);
		IsCombatAlertUseFeedbackVoice = ini.Get_Bool(AUDIOVISUAL, "CombatAlert.UseFeedbackVoice", IsCombatAlertUseFeedbackVoice);
		IsCombatAlertUseAttackVoice = ini.Get_Bool(AUDIOVISUAL, "CombatAlert.UseAttackVoice", IsCombatAlertUseAttackVoice);
		IsCombatAlertUseEVA = ini.Get_Bool(AUDIOVISUAL, "CombatAlert.UseEVA", IsCombatAlertUseEVA);
		IsMindControlPermanentReplaceSilent = ini.Get_Bool(AUDIOVISUAL, "MindControl.Permanent.ReplaceSilent", IsMindControlPermanentReplaceSilent);
		if (ini.Is_Present(AUDIOVISUAL, "RadialIndicatorVisibility")) {
			IsRadialIndicatorVisibilitySet = true;
			RadialIndicatorVisibility = Get_Affected_Houses(ini, AUDIOVISUAL, "RadialIndicatorVisibility", RadialIndicatorVisibility);
		}
		MasterMindOverloadDeathSound = ini.Get_VocType(AUDIOVISUAL, "MasterMindOverloadDeathSound", MasterMindOverloadDeathSound);
		ChronoOutSound = ini.Get_VocType(AUDIOVISUAL, "ChronoOutSound", ChronoOutSound);
		LetsDoTheTimeWarpOutAgain = ini.Get_VocType(AUDIOVISUAL, "LetsDoTheTimeWarpOutAgain", LetsDoTheTimeWarpOutAgain);
		LetsDoTheTimeWarpInAgain = ini.Get_VocType(AUDIOVISUAL, "LetsDoTheTimeWarpInAgain", LetsDoTheTimeWarpInAgain);
		SpyPlaneCamera = ini.Get_VocType(AUDIOVISUAL, "SpyPlaneCamera", SpyPlaneCamera);
		SpyPlaneCameraFrames = ini.Get_Int(AUDIOVISUAL, "SpyPlaneCameraFrames", SpyPlaneCameraFrames);
		TreeFire = TGet_TypeList<AnimTypeClass>(ini, AUDIOVISUAL, "TreeFire", TreeFire);
		MetallicDebris = TGet_TypeList<AnimTypeClass>(ini, AUDIOVISUAL, "MetallicDebris", MetallicDebris);
		BridgeExplosions = TGet_TypeList<AnimTypeClass>(ini, AUDIOVISUAL, "BridgeExplosions", BridgeExplosions);
		BridgeExplosions = TGet_TypeList<AnimTypeClass>(ini, YR_GENERAL, "BridgeExplosions", BridgeExplosions);
		OnFire = TGet_TypeList<AnimTypeClass>(ini, AUDIOVISUAL, "OnFire", OnFire);
		Smoke1 = TGet_Class(ini, AUDIOVISUAL, "Smoke", Smoke1);
		Smoke2 = TGet_Class(ini, AUDIOVISUAL, "Smoke", Smoke2);
		FirestormActiveAnim = TGet_Class(ini, AUDIOVISUAL, "FirestormActiveAnim", FirestormActiveAnim);
		FirestormIdleAnim = TGet_Class(ini, AUDIOVISUAL, "FirestormIdleAnim", FirestormIdleAnim);
		FirestormAirAnim = TGet_Class(ini, AUDIOVISUAL, "FirestormAirAnim", FirestormAirAnim);
		FirestormGroundAnim = TGet_Class(ini, AUDIOVISUAL, "FirestormGroundAnim", FirestormGroundAnim);
		Parachute = TGet_Class(ini, AUDIOVISUAL, "Parachute", Parachute);
		BombParachute = TGet_Class(ini, AUDIOVISUAL, "BombParachute", BombParachute);
		SmallFire = TGet_Class(ini, AUDIOVISUAL, "SmallFire", SmallFire);
		LargeFire = TGet_Class(ini, AUDIOVISUAL, "LargeFire", LargeFire);
		IsAnimationFires = ini.Get_Bool(AUDIOVISUAL, "AnimationFires", IsAnimationFires);
		IsRing1Glow = ini.Get_Bool(AUDIOVISUAL, "Ring1Glow", IsRing1Glow);
		IsBodyFrameFromIdle = ini.Get_Bool(AUDIOVISUAL, "BodyFrameFromIdle", IsBodyFrameFromIdle);
		IsAllyReveal = ini.Get_Bool(AUDIOVISUAL, "AllyReveal", IsAllyReveal);
		ConditionGreen = 1;
		ConditionRed = ini.Get_Float(AUDIOVISUAL, "ConditionRed", ConditionRed);
		ConditionYellow = ini.Get_Float(AUDIOVISUAL, "ConditionYellow", ConditionYellow);
		DropZoneRadius = ini.Get_Lepton(AUDIOVISUAL, "DropZoneRadius", DropZoneRadius);
		FlareAnim = TGet_Class(ini, AUDIOVISUAL, "DropZoneAnim", FlareAnim);
		FlareAnim = TGet_Class(ini, YR_GENERAL, "DropZoneAnim", FlareAnim);
		IsHealthBar = ini.Get_Bool(AUDIOVISUAL, "EnemyHealth", IsHealthBar);
		Gravity = ini.Get_Int(AUDIOVISUAL, "Gravity", Gravity);
		RandomAnimateTime = ini.Get_Float(AUDIOVISUAL, "IdleActionFrequency", RandomAnimateTime);
		MessageDelay = ini.Get_Float(AUDIOVISUAL, "MessageDelay", MessageDelay);
		MovieTime = ini.Get_Float(AUDIOVISUAL, "MovieTime", MovieTime);
		IsNamed = ini.Get_Bool(AUDIOVISUAL, "NamedCivilians", IsNamed);

		SavourDelay = ini.Get_Float(AUDIOVISUAL, "SavourDelay", SavourDelay);
		ShroudRate = ini.Get_Float(AUDIOVISUAL, "ShroudRate", ShroudRate);
		FogRate = ini.Get_Float(AUDIOVISUAL, "FogRate", FogRate);
		VeinGrowthRate = ini.Get_Float(AUDIOVISUAL, "VeinGrowthRate", VeinGrowthRate);
		IceGrowthRate = ini.Get_Float(AUDIOVISUAL, "IceGrowthRate", IceGrowthRate);
		IceSolidifyDelay = ini.Get_Int(AUDIOVISUAL, "IceSolidifyFrameTime", IceSolidifyDelay);

		IceCrackSounds.Clear();
		IceCrackSounds = ini.Get_VocType_List(ini, AUDIOVISUAL, "IceCrackSounds", IceCrackSounds);

		AmbientLightChangeRate = ini.Get_Float(AUDIOVISUAL, "AmbientChangeRate", AmbientLightChangeRate);
		AmbientLightChangeStep = ini.Get_Float(AUDIOVISUAL, "AmbientChangeStep", AmbientLightChangeStep);
		SpeakDelay = ini.Get_Float(AUDIOVISUAL, "SpeakDelay", SpeakDelay);
		StealthSpeakDelay = ini.Get_Float(AUDIOVISUAL, "StealthSpeakDelay", StealthSpeakDelay);
		SubterraneanSpeakDelay = ini.Get_Float(AUDIOVISUAL, "SubterraneanSpeakDelay", SubterraneanSpeakDelay);
		TimerWarning = ini.Get_Float(AUDIOVISUAL, "TimerWarning", TimerWarning);

		ExtraUnitLight = (int)(NORMAL_LIGHT * ini.Get_Float(AUDIOVISUAL, "ExtraUnitLight", ExtraUnitLight / NORMAL_LIGHT));
		ExtraInfantryLight = (int)(NORMAL_LIGHT * ini.Get_Float(AUDIOVISUAL, "ExtraInfantryLight", ExtraInfantryLight / NORMAL_LIGHT));
		ExtraAircraftLight = (int)(NORMAL_LIGHT * ini.Get_Float(AUDIOVISUAL, "ExtraAircraftLight", ExtraAircraftLight / NORMAL_LIGHT) );

		EMPulseSparkles = TGet_Class(ini, AUDIOVISUAL, "EMPulseSparkles", EMPulseSparkles);
		EMPulseSparkles = TGet_Class(ini, YR_GENERAL, "EMPulseSparkles", EMPulseSparkles);
		WebbedInfantry = TGet_Class(ini, AUDIOVISUAL, "WebbedInfantry", WebbedInfantry);
		return(true);
	}
	return(false);
}


/// <summary>
/// Fetches the crate control values.
/// These are the values the crate system works from -- how many crates the map is to carry,
/// how far from the crate a unit may be and still claim it, how long before a claimed crate
/// is replaced, and which bonus the wood and silver crates hand out.
/// </summary>
/// <returns>bool; Was a crate rules section found in the control file?</returns>
bool RulesClass::Crate_Rules(CCINIClass const & ini)
{
	static char const * const CRATERULES = "CrateRules";
	if (ini.Is_Present(CRATERULES)) {
		IsFreeMCV = ini.Get_Bool(CRATERULES, "FreeMCV", IsFreeMCV);
		WoodCrateImg = TGet_Class(ini, CRATERULES, "WoodCrateImg", WoodCrateImg);
		CrateImg = TGet_Class(ini, CRATERULES, "CrateImg", CrateImg);
		WaterCrateImg = TGet_Class(ini, CRATERULES, "WaterCrateImg", WaterCrateImg);
		HealCrateSound = ini.Get_VocType(CRATERULES, "HealCrateSound", HealCrateSound);
		CrateMinimum = ini.Get_Int(CRATERULES, "CrateMinimum", CrateMinimum);
		CrateMaximum = ini.Get_Int(CRATERULES, "CrateMaximum", CrateMaximum);
		CrateRadius = ini.Get_Lepton(CRATERULES, "CrateRadius", CrateRadius);
		CrateTime = ini.Get_Float(CRATERULES, "CrateRegen", CrateTime);
		UnitCrateType = TGet_Class(ini, CRATERULES, "UnitCrateType", UnitCrateType);
		SoloCrateMoney = ini.Get_Int(CRATERULES, "SoloCrateMoney", SoloCrateMoney);
		CrateMoneyBonus = ini.Get_Int(CRATERULES, "CrateMoneyBonus", CrateMoneyBonus);
		CrateMoneyBonus = ini.Get_Int(CRATERULES, "RandomCrateMoney", CrateMoneyBonus);
		IsArmorCrateStacking = ini.Get_Bool(CRATERULES, "ArmorCrateStacks", IsArmorCrateStacking);
		IsFirepowerCrateStacking = ini.Get_Bool(CRATERULES, "FirepowerCrateStacks", IsFirepowerCrateStacking);
		SilverCrate = ini.Get_CrateType(CRATERULES, "SilverCrate", SilverCrate);
		WoodCrate = ini.Get_CrateType(CRATERULES, "WoodCrate", WoodCrate);
		WaterCrate = ini.Get_CrateType(CRATERULES, "WaterCrate", WaterCrate);
		return(true);
	}
	return(false);
}


/// <summary>
/// Fetches the radiation values.
/// </summary>
/// <returns>bool; Was the [Radiation] section found and processed?</returns>
bool RulesClass::Radiation(CCINIClass const & ini)
{
	static char const * const RADIATION = "Radiation";
	if (ini.Is_Present(RADIATION)) {
		RadColor = ini.Get_RGBClass(RADIATION, "RadColor", RadColor);
		RadDurationMultiple = ini.Get_Int(RADIATION, "RadDurationMultiple", RadDurationMultiple);
		RadApplicationDelay = ini.Get_Int(RADIATION, "RadApplicationDelay", RadApplicationDelay);
		RadLevelMax = ini.Get_Int(RADIATION, "RadLevelMax", RadLevelMax);
		RadLevelDelay = ini.Get_Int(RADIATION, "RadLevelDelay", RadLevelDelay);
		RadLightDelay = ini.Get_Int(RADIATION, "RadLightDelay", RadLightDelay);
		RadLevelFactor = ini.Get_Float(RADIATION, "RadLevelFactor", RadLevelFactor);
		RadLightFactor = ini.Get_Float(RADIATION, "RadLightFactor", RadLightFactor);
		RadTintFactor = ini.Get_Float(RADIATION, "RadTintFactor", RadTintFactor);
		RadSiteWarhead = TGet_Class(ini, RADIATION, "RadSiteWarhead", RadSiteWarhead);
		return(true);
	}
	return(false);
}


/// <summary>
/// Fetches the range bonus a firer gets for standing above its target (RulesClass::ElevationModel).
/// </summary>
/// <returns>bool; Was the [ElevationModel] section found and processed?</returns>
bool RulesClass::Elevation_Model(CCINIClass const & ini)
{
	static char const * const ELEVATIONMODEL = "ElevationModel";
	if (ini.Is_Present(ELEVATIONMODEL)) {
		ElevationIncrement = ini.Get_Int(ELEVATIONMODEL, "ElevationIncrement", ElevationIncrement);
		ElevationIncrementBonus = ini.Get_Float(ELEVATIONMODEL, "ElevationIncrementBonus", ElevationIncrementBonus);
		ElevationBonusCap = ini.Get_Float(ELEVATIONMODEL, "ElevationBonusCap", ElevationBonusCap);
		return(true);
	}
	return(false);
}


/// <summary>
/// Fetches the combat and damage control values.
/// This section holds the constants the combat system works from -- the damage figures for
/// the fixed weapons, the scatter of ballistic and homing projectiles, the crushing and
/// suppression distances, and the scorches, craters and smoke systems left behind.
/// </summary>
/// <returns>bool; Was a combat damage section found in the control file?</returns>
bool RulesClass::Combat_Damage(CCINIClass const & ini)
{
	static char const * const COMBATDAMAGE = "CombatDamage";
	if (ini.Is_Present(COMBATDAMAGE)) {
		WeaponDefault.Read_Combat(ini, COMBATDAMAGE);
		AmmoCrateDamage = ini.Get_Int(COMBATDAMAGE, "AmmoCrateDamage", AmmoCrateDamage);
		// gamemd keeps these multipliers as float32 truncated from the INI value (RulesClass reader, (float) stores).
		OccupyDamageMultiplier = Read_Rules_Single(ini, COMBATDAMAGE, "OccupyDamageMultiplier", OccupyDamageMultiplier);
		OpenToppedDamageMultiplier = Read_Rules_Single(ini, COMBATDAMAGE, "OpenToppedDamageMultiplier", OpenToppedDamageMultiplier);
		BerserkROFMultiplier = Read_Rules_Single(ini, COMBATDAMAGE, "BerserkROFMultiplier", BerserkROFMultiplier);
		CrushSpeed = ini.Get_Double(COMBATDAMAGE, "CrushSpeed", CrushSpeed);
		OpenToppedRangeBonus = ini.Get_Int(COMBATDAMAGE, "OpenToppedRangeBonus", OpenToppedRangeBonus);
		OpenTransportRangeBonus = ini.Get_Int(COMBATDAMAGE, "OpenTransport.RangeBonus", OpenTransportRangeBonus);
		OpenTransportDamageMultiplier = ini.Get_Float(COMBATDAMAGE, "OpenTransport.DamageMultiplier", OpenTransportDamageMultiplier);
		IsAutoDeathAllowLimboed = ini.Get_Bool(COMBATDAMAGE, "AutoDeath.AllowLimboed", IsAutoDeathAllowLimboed);
		IsAutoDeathTechnosDontExistAllowLimboed = ini.Get_Bool(COMBATDAMAGE, "AutoDeath.TechnosDontExist.AllowLimboed", IsAutoDeathTechnosDontExistAllowLimboed);
		IsAutoDeathTechnosExistAllowLimboed = ini.Get_Bool(COMBATDAMAGE, "AutoDeath.TechnosExist.AllowLimboed", IsAutoDeathTechnosExistAllowLimboed);
		IsShrapnelAffectsGround = ini.Get_Bool(COMBATDAMAGE, "Shrapnel.AffectsGround", IsShrapnelAffectsGround);
		IsShrapnelAffectsBuildings = ini.Get_Bool(COMBATDAMAGE, "Shrapnel.AffectsBuildings", IsShrapnelAffectsBuildings);
		IsShieldApplyArmorMult = ini.Get_Bool(COMBATDAMAGE, "ShieldApplyArmorMult", IsShieldApplyArmorMult);
		IsProjectileInterceptable = ini.Get_Bool(COMBATDAMAGE, "ProjectileInterceptable", IsProjectileInterceptable);
		IsInterceptorGuardRangeCylindrical = ini.Get_Bool(COMBATDAMAGE, "Interceptor.GuardRange.IsCylindrical", IsInterceptorGuardRangeCylindrical);
		IsInterceptorApplyFirepowerMult = ini.Get_Bool(COMBATDAMAGE, "Interceptor.ApplyFirepowerMult", IsInterceptorApplyFirepowerMult);
		IsCritApplyChancePerTarget = ini.Get_Bool(COMBATDAMAGE, "Crit.ApplyChancePerTarget", IsCritApplyChancePerTarget);
		IsCritExtraDamageApplyFirepowerMult = ini.Get_Bool(COMBATDAMAGE, "Crit.ExtraDamage.ApplyFirepowerMult", IsCritExtraDamageApplyFirepowerMult);
		IsSplitsTargetingDistanceCylindrical = ini.Get_Bool(COMBATDAMAGE, "Splits.TargetingDistance.Cylindrical", IsSplitsTargetingDistanceCylindrical);
		IsSplitsAllowRepeatTargets = ini.Get_Bool(COMBATDAMAGE, "Splits.AllowRepeatTargets", IsSplitsAllowRepeatTargets);
		IsSplitsUseWeaponTargeting = ini.Get_Bool(COMBATDAMAGE, "Splits.UseWeaponTargeting", IsSplitsUseWeaponTargeting);
		IsAirburstUseCluster = ini.Get_Bool(COMBATDAMAGE, "Airburst.UseCluster", IsAirburstUseCluster);
		IsAirburstTargetAsSourceSkipHeight = ini.Get_Bool(COMBATDAMAGE, "Airburst.TargetAsSource.SkipHeight", IsAirburstTargetAsSourceSkipHeight);
		ProjectileDefault.Read_CombatDamage(ini, COMBATDAMAGE);
		IsAirburstWeaponApplyFirepowerMult = ini.Get_Bool(COMBATDAMAGE, "AirburstWeapon.ApplyFirepowerMult", IsAirburstWeaponApplyFirepowerMult);
		IsCritAnimOnAffectedTargets = ini.Get_Bool(COMBATDAMAGE, "Crit.AnimOnAffectedTargets", IsCritAnimOnAffectedTargets);
		IsCritSuppressWhenIntercepted = ini.Get_Bool(COMBATDAMAGE, "Crit.SuppressWhenIntercepted", IsCritSuppressWhenIntercepted);
		BunkerDamageMultiplier = ini.Get_Float(COMBATDAMAGE, "BunkerDamageMultiplier", BunkerDamageMultiplier);
		BunkerROFMultiplier = ini.Get_Float(COMBATDAMAGE, "BunkerROFMultiplier", BunkerROFMultiplier);
		BunkerWeaponRangeBonus = ini.Get_Int(COMBATDAMAGE, "BunkerWeaponRangeBonus", BunkerWeaponRangeBonus);
		OpenToppedWarpDistance = ini.Get_Int(COMBATDAMAGE, "OpenToppedWarpDistance", OpenToppedWarpDistance);
		std::string const recover = ini.Get_String(COMBATDAMAGE, "EMPAIRecoverMission");
		if (!recover.empty()) {
			EMPAIRecoverMission = MissionClass::Mission_From_Name(recover.c_str());
		}
		IvanWarhead = TGet_Class(ini, COMBATDAMAGE, "IvanWarhead", IvanWarhead);
		IvanDamage = ini.Get_Int(COMBATDAMAGE, "IvanDamage", IvanDamage);
		IvanTimedDelay = ini.Get_Int(COMBATDAMAGE, "IvanTimedDelay", IvanTimedDelay);
		IsCanDetonateTimeBomb = ini.Get_Bool(COMBATDAMAGE, "CanDetonateTimeBomb", IsCanDetonateTimeBomb);
		IsCanDetonateDeathBomb = ini.Get_Bool(COMBATDAMAGE, "CanDetonateDeathBomb", IsCanDetonateDeathBomb);
		IsAutoRepel = ini.Get_Bool(COMBATDAMAGE, "AutoRepel", IsAutoRepel);
		IsPlayerAutoRepel = ini.Get_Bool(COMBATDAMAGE, "PlayerAutoRepel", IsPlayerAutoRepel);
		DeathWeapon = TGet_Class(ini, COMBATDAMAGE, "DeathWeapon", DeathWeapon);
		IvanIconFlickerRate = ini.Get_Int(COMBATDAMAGE, "IvanIconFlickerRate", IvanIconFlickerRate);
		OccupyROFMultiplier = Read_Rules_Single(ini, COMBATDAMAGE, "OccupyROFMultiplier", OccupyROFMultiplier);
		OccupyWeaponRange = ini.Get_Int(COMBATDAMAGE, "OccupyWeaponRange", OccupyWeaponRange);
		IronCurtainDuration = ini.Get_Int(COMBATDAMAGE, "IronCurtainDuration", IronCurtainDuration);
		PsychicRevealRadius = ini.Get_Int(COMBATDAMAGE, "PsychicRevealRadius", PsychicRevealRadius);
		PermaControlledAnimationType = TGet_Class(ini, COMBATDAMAGE, "PermaControlledAnimationType", PermaControlledAnimationType);
		ControlledAnimationType = TGet_Class(ini, COMBATDAMAGE, "ControlledAnimationType", ControlledAnimationType);
		MindControlAttackLineFrames = ini.Get_Int(COMBATDAMAGE, "MindControlAttackLineFrames", MindControlAttackLineFrames);
		OverloadCount = ini.Get_IntList(COMBATDAMAGE, "OverloadCount", OverloadCount);
		OverloadDamage = ini.Get_IntList(COMBATDAMAGE, "OverloadDamage", OverloadDamage);
		OverloadFrames = ini.Get_IntList(COMBATDAMAGE, "OverloadFrames", OverloadFrames);
		IonCannonDamage = ini.Get_Int(COMBATDAMAGE, "IonCannonDamage", IonCannonDamage);
		RailgunDamageRadius = ini.Get_Int(COMBATDAMAGE, "RailgunDamageRadius", RailgunDamageRadius);
		TiberiumExplosionDamage = ini.Get_Int(COMBATDAMAGE, "TiberiumExplosionDamage", TiberiumExplosionDamage);
		TiberiumStrength = ini.Get_Int(COMBATDAMAGE, "TiberiumStrength", TiberiumStrength);
		Scorches = TGet_TypeList<SmudgeTypeClass>(ini, COMBATDAMAGE, "Scorches", Scorches);
		Scorches1 = TGet_TypeList<SmudgeTypeClass>(ini, COMBATDAMAGE, "Scorches1", Scorches1);
		Scorches2 = TGet_TypeList<SmudgeTypeClass>(ini, COMBATDAMAGE, "Scorches2", Scorches2);
		Scorches3 = TGet_TypeList<SmudgeTypeClass>(ini, COMBATDAMAGE, "Scorches3", Scorches3);
		Scorches4 = TGet_TypeList<SmudgeTypeClass>(ini, COMBATDAMAGE, "Scorches4", Scorches4);
		Craters = TGet_TypeList<SmudgeTypeClass>(ini, COMBATDAMAGE, "Craters", Craters);
		SplashList = TGet_TypeList<AnimTypeClass>(ini, COMBATDAMAGE, "SplashList", SplashList);
		FlameDamage = TGet_Class(ini, COMBATDAMAGE, "FlameDamage", FlameDamage);
		FlameDamage2 = TGet_Class(ini, COMBATDAMAGE, "FlameDamage2", FlameDamage2);
		C4Warhead = TGet_Class(ini, COMBATDAMAGE, "C4Warhead", C4Warhead);
		CrushWarhead = TGet_Class(ini, COMBATDAMAGE, "CrushWarhead", CrushWarhead);
		FallingDamageMultiplier = ini.Get_Float(COMBATDAMAGE, "FallingDamageMultiplier", FallingDamageMultiplier);
		CurrentStrengthDamage = ini.Get_Bool(COMBATDAMAGE, "CurrentStrengthDamage", CurrentStrengthDamage);
		DrainMoneyFrameDelay = ini.Get_Int(COMBATDAMAGE, "DrainMoneyFrameDelay", DrainMoneyFrameDelay);
		DrainMoneyAmount = ini.Get_Int(COMBATDAMAGE, "DrainMoneyAmount", DrainMoneyAmount);
		DrainAnimationType = TGet_Class(ini, COMBATDAMAGE, "DrainAnimationType", DrainAnimationType);
		V3Warhead = TGet_Class(ini, COMBATDAMAGE, "V3Warhead", V3Warhead);
		V3EliteWarhead = TGet_Class(ini, COMBATDAMAGE, "V3EliteWarhead", V3EliteWarhead);
		DMislWarhead = TGet_Class(ini, COMBATDAMAGE, "DMislWarhead", DMislWarhead);
		DMislEliteWarhead = TGet_Class(ini, COMBATDAMAGE, "DMislEliteWarhead", DMislEliteWarhead);
		CMislWarhead = TGet_Class(ini, COMBATDAMAGE, "CMislWarhead", CMislWarhead);
		CMislEliteWarhead = TGet_Class(ini, COMBATDAMAGE, "CMislEliteWarhead", CMislEliteWarhead);
		IonCannonWarhead = TGet_Class(ini, COMBATDAMAGE, "IonCannonWarhead", IonCannonWarhead);
		FirestormWarhead = TGet_Class(ini, COMBATDAMAGE, "FirestormWarhead", FirestormWarhead);
		VeinholeWarhead = TGet_Class(ini, COMBATDAMAGE, "VeinholeWarhead", VeinholeWarhead);
		DefaultFirestormExplosionSystem = TGet_Class(ini, COMBATDAMAGE, "DefaultFirestormExplosionSystem", DefaultFirestormExplosionSystem);
		DefaultLargeGreySmokeSystem = TGet_Class(ini, COMBATDAMAGE, "DefaultLargeGreySmokeSystem", DefaultLargeGreySmokeSystem);
		DefaultSmallGreySmokeSystem = TGet_Class(ini, COMBATDAMAGE, "DefaultSmallGreySmokeSystem", DefaultSmallGreySmokeSystem);
		DefaultSparkSystem = TGet_Class(ini, COMBATDAMAGE, "DefaultSparkSystem", DefaultSparkSystem);
		DefaultLargeRedSmokeSystem = TGet_Class(ini, COMBATDAMAGE, "DefaultLargeRedSmokeSystem", DefaultLargeRedSmokeSystem);
		DefaultSmallRedSmokeSystem = TGet_Class(ini, COMBATDAMAGE, "DefaultSmallRedSmokeSystem", DefaultSmallRedSmokeSystem);
		DefaultDebrisSmokeSystem = TGet_Class(ini, COMBATDAMAGE, "DefaultDebrisSmokeSystem", DefaultDebrisSmokeSystem);
		DefaultFireStreamSystem = TGet_Class(ini, COMBATDAMAGE, "DefaultFireStreamSystem", DefaultFireStreamSystem);
		DefaultTestParticleSystem = TGet_Class(ini, COMBATDAMAGE, "DefaultTestParticleSystem", DefaultTestParticleSystem);
		DefaultRepairParticleSystem = TGet_Class(ini, COMBATDAMAGE, "DefaultRepairParticleSystem", DefaultRepairParticleSystem);
		IsBerzerkAllowed = ini.Get_Bool(COMBATDAMAGE, "BerzerkAllowed", IsBerzerkAllowed);
		TurboBoost = ini.Get_Float(COMBATDAMAGE, "TurboBoost", TurboBoost);
		AtomDamage = ini.Get_Int(COMBATDAMAGE, "AtomDamage", AtomDamage);
		BallisticScatter = ini.Get_Lepton(COMBATDAMAGE, "BallisticScatter", BallisticScatter);
		BridgeStrength = ini.Get_Int(COMBATDAMAGE, "BridgeStrength", BridgeStrength);
		C4Delay = ini.Get_Float(COMBATDAMAGE, "C4Delay", C4Delay);
		CrushDistance = ini.Get_Lepton(COMBATDAMAGE, "Crush", CrushDistance);
		ExplosionSpread = ini.Get_Float(COMBATDAMAGE, "ExpSpread", ExplosionSpread);
		SupressRadius = ini.Get_Lepton(COMBATDAMAGE, "FireSupress", SupressRadius);
		HomingScatter = ini.Get_Lepton(COMBATDAMAGE, "HomingScatter", HomingScatter);
		MaxDamage = ini.Get_Int(COMBATDAMAGE, "MaxDamage", MaxDamage);
		MinDamage = ini.Get_Int(COMBATDAMAGE, "MinDamage", MinDamage);
		IsExplosiveHarvester = ini.Get_Bool(COMBATDAMAGE, "TiberiumExplosive", IsExplosiveHarvester);
		TiberiumExplosiveWarhead = TGet_Class(ini, COMBATDAMAGE, "TiberiumExplosiveWarhead", TiberiumExplosiveWarhead);
		TiberiumExplosiveAnim = TGet_Class(ini, COMBATDAMAGE, "TiberiumExplosiveAnim", TiberiumExplosiveAnim);
		IsAutoCrush = ini.Get_Bool(COMBATDAMAGE, "PlayerAutoCrush", IsAutoCrush);
		IsSmartDefense = ini.Get_Bool(COMBATDAMAGE, "PlayerReturnFire", IsSmartDefense);
		IsScatter = ini.Get_Bool(COMBATDAMAGE, "PlayerScatter", IsScatter);
		IsTreeTarget = ini.Get_Bool(COMBATDAMAGE, "TreeTargeting", IsTreeTarget);
		Incoming = ini.Get_MPHType(COMBATDAMAGE, "Incoming", Incoming);
		CollapseChance = ini.Get_Int(COMBATDAMAGE, "CollapseChance", CollapseChance);
		return(true);
	}
	return(false);
}


/// <summary>
/// Creates the color schemes declared in the control file.
/// Each entry names a scheme and gives the hue, saturation and value that the game palette
/// is to be remapped through. Both a flat scheme and a full intensity ramp are built for
/// every entry, since the drawing code asks for whichever suits the object being drawn.
/// </summary>
/// <returns>bool; Were any color schemes declared?</returns>
bool RulesClass::Color_Schemes(CCINIClass const & ini)
{
	static char const * const COLORS = "Colors";
	if (ini.Is_Present(COLORS)) {
		int count = ini.Entry_Count(COLORS);
		for (int i = 0; i < count; i++) {
			HSVClass hsv = ini.Get_HSVClass(COLORS, ini.Get_Entry(COLORS, i), HSVClass());
			ColorScheme::Find_Or_Make(ini.Get_Entry(COLORS, i), hsv, SchemePalette, GamePalette, 1);
			ColorScheme::Find_Or_Make(ini.Get_Entry(COLORS, i), hsv, SchemePalette, GamePalette, NUM_INTENSITY_LEVELS);
		}
		return(true);
	}
	return(false);
}


namespace {

struct StockPrerequisiteGroup
{
	char const * Name;
	int Group;
	TypeList<int> RulesClass::* Buildings;
};

StockPrerequisiteGroup const StockPrerequisiteGroups[] = {
	{"POWER", STRUCT_G_POWER, &RulesClass::PrerequisitePower},
	{"FACTORY", STRUCT_G_FACTORY, &RulesClass::PrerequisiteFactory},
	{"BARRACKS", STRUCT_G_BARRACKS, &RulesClass::PrerequisiteBarracks},
	{"RADAR", STRUCT_G_RADAR, &RulesClass::PrerequisiteRadar},
	{"TECH", STRUCT_G_TECH, &RulesClass::PrerequisiteTech},
	{"GDIFACTORY", STRUCT_G_GDIFACTORY, &RulesClass::PrerequisiteGDIFactory},
	{"NODFACTORY", STRUCT_G_NODFACTORY, &RulesClass::PrerequisiteNodFactory},
	{"PROC", STRUCT_G_PROC, &RulesClass::PrerequisiteProc},
};

// Ares names the alternate key after the group with only its first letter upper case, as PrerequisiteNavalyardAlternate.
std::string Alternate_Key(std::string const & group)
{
	std::string key = "Prerequisite";
	for (std::size_t index = 0; index < group.size(); index++) {
		key += (char)(index == 0 ? toupper((unsigned char)group[index]) : tolower((unsigned char)group[index]));
	}
	return(key + "Alternate");
}

}


void GenericPrerequisiteClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Name);
	stream.Serialize(Buildings);
	stream.Serialize(Alternates);
}


std::optional<int> RulesClass::Prerequisite_Group(char const * name) const
{
	for (StockPrerequisiteGroup const & stock : StockPrerequisiteGroups) {
		if (stricmp(stock.Name, name) == 0) {
			return(stock.Group);
		}
	}
	for (std::size_t index = 0; index < GenericPrerequisites.size(); index++) {
		if (stricmp(GenericPrerequisites[index].Name.c_str(), name) == 0) {
			return(STRUCT_G_CUSTOM - (int)index);
		}
	}
	return(std::nullopt);
}


TypeList<int> const * RulesClass::Prerequisite_Group_Buildings(int group) const
{
	for (StockPrerequisiteGroup const & stock : StockPrerequisiteGroups) {
		if (stock.Group == group) {
			return(&(this->*stock.Buildings));
		}
	}
	GenericPrerequisiteClass const * custom = Custom_Prerequisite_Group(group);
	return(custom != NULL ? &custom->Buildings : NULL);
}


GenericPrerequisiteClass const * RulesClass::Custom_Prerequisite_Group(int group) const
{
	int const index = STRUCT_G_CUSTOM - group;
	if (index < 0 || index >= (int)GenericPrerequisites.size()) {
		return(NULL);
	}
	return(&GenericPrerequisites[index]);
}


/// <summary>
/// Reads the lists of object types and of scripts that the Phobos trigger events and script lines name by index. As in
/// Phobos, each file adds its lists after those of the files before it, so a map's own lists follow those of the rules.
/// </summary>
void RulesClass::Team_Script_Lists(CCINIClass const & ini)
{
	auto const read = [&ini](char const * section, std::vector<std::vector<std::string>> & lists) {
		int const count = ini.Entry_Count(section);
		for (int index = 0; index < count; index++) {
			lists.push_back(ObjectKeyRules::Split_List(ini.Get_String(section, ini.Get_Entry(section, index))));
		}
	};
	read("AITargetTypes", AITargetTypeLists);
	read("AIScriptsList", AIScriptLists);
}


/// <summary>
/// Reads the Ares [GenericPrerequisites] groups and the [General] Prerequisite<Name>Alternate key of each group
/// it adds. A stock group name (POWER, FACTORY, BARRACKS, RADAR, TECH, PROC) replaces the matching [General]
/// PrerequisiteX list; PrerequisiteProcAlternate stays as it is. A group lists buildings only.
/// </summary>
/// <returns>bool; Was a [GenericPrerequisites] section found?</returns>
bool RulesClass::Generic_Prerequisites(CCINIClass const & ini)
{
	static char const * const SECTION = "GenericPrerequisites";
	bool const present = ini.Is_Present(SECTION);
	int const count = present ? ini.Entry_Count(SECTION) : 0;
	for (int entry = 0; entry < count; entry++) {
		char const * name = ini.Get_Entry(SECTION, entry);
		TypeList<int> buildings = ini.Get_BuildingType_List(ini, SECTION, name, TypeList<int>());
		for (int index = buildings.Count() - 1; index >= 0; index--) {
			if (buildings[index] < 0) {
				buildings.Delete_Index(index);
			}
		}

		std::optional<int> const group = Prerequisite_Group(name);
		if (!group.has_value()) {
			GenericPrerequisites.push_back(GenericPrerequisiteClass{name, buildings, {}});
		} else if (*group <= STRUCT_G_CUSTOM) {
			GenericPrerequisites[STRUCT_G_CUSTOM - *group].Buildings = buildings;
		} else {
			for (StockPrerequisiteGroup const & stock : StockPrerequisiteGroups) {
				if (stock.Group == *group) {
					this->*stock.Buildings = buildings;
				}
			}
		}
	}

	for (GenericPrerequisiteClass & group : GenericPrerequisites) {
		std::string const key = Alternate_Key(group.Name);
		if (ini.Is_Present("General", key.c_str())) {
			group.Alternates.Clear();
			for (std::string const & name : ObjectKeyRules::Split_List(ini.Get_String("General", key.c_str()))) {
				TechnoTypeClass const * type = TechnoTypeClass::From_Name(name.c_str());
				if (type != NULL) {
					group.Alternates.Add(type);
				}
			}
		}
	}
	return(present);
}


/***********************************************************************************************
 * RulesClass::General -- Process the general main game rules.                                 *
 *                                                                                             *
 *    This fetches the control constants uses for regular game processing. Any game behavior   *
 *    controlling values that don't properly fit in any of the other catagories will be        *
 *    stored here.                                                                             *
 *                                                                                             *
 * INPUT:   ini   -- Reference to the database to fetch the values from.                       *
 *                                                                                             *
 * OUTPUT:  bool; Was the general section found and processed?                                 *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/08/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool RulesClass::General(CCINIClass const & ini)
{
	static char const * const GENERAL = "General";

	IsRepairBaseNodes = ini.Get_Bool("Basic", "RepairBaseNodes", IsRepairBaseNodes);
	if (ini.Is_Present(GENERAL)) {
		LargeVisceroid = TGet_Class(ini, GENERAL, "LargeVisceroid", LargeVisceroid);
		IronCurtainInvokeAnim = TGet_Class(ini, GENERAL, "IronCurtainInvokeAnim", IronCurtainInvokeAnim);
		IsChronoInfantryCrush = ini.Get_Bool(GENERAL, "ChronoInfantryCrush", IsChronoInfantryCrush);
		IsCloningFacilityIgnoresFactories = ini.Get_Bool(GENERAL, "CloningFacilityIgnoresFactories", IsCloningFacilityIgnoresFactories);
		BountyEnablers = TGet_TypeList<BuildingTypeClass>(ini, GENERAL, "BountyEnablers", BountyEnablers);
		IsEnemyInsignia = ini.Get_Bool(GENERAL, "EnemyInsignia", IsEnemyInsignia);
		NukeTakeOff = TGet_Class(ini, GENERAL, "NukeTakeOff", NukeTakeOff);
		V3Rocket.Read(ini, GENERAL, "V3Rocket");
		SlaveMinerShortScan = ini.Get_Lepton(GENERAL, "SlaveMinerShortScan", SlaveMinerShortScan);
		SlaveMinerSlaveScan = ini.Get_Lepton(GENERAL, "SlaveMinerSlaveScan", SlaveMinerSlaveScan);
		SlaveMinerLongScan = ini.Get_Lepton(GENERAL, "SlaveMinerLongScan", SlaveMinerLongScan);
		SlaveMinerScanCorrection = ini.Get_Lepton(GENERAL, "SlaveMinerScanCorrection", SlaveMinerScanCorrection);
		SlaveMinerKickFrameDelay = ini.Get_Int(GENERAL, "SlaveMinerKickFrameDelay", SlaveMinerKickFrameDelay);
		DMisl.Read(ini, GENERAL, "DMisl");
		CMisl.Read(ini, GENERAL, "CMisl");
		ChronoPlacement = TGet_Class(ini, GENERAL, "ChronoPlacement", ChronoPlacement);
		ChronoBlast = TGet_Class(ini, GENERAL, "ChronoBlast", ChronoBlast);
		ChronoBlastDest = TGet_Class(ini, GENERAL, "ChronoBlastDest", ChronoBlastDest);
		WarpIn = TGet_Class(ini, GENERAL, "WarpIn", WarpIn);
		WarpOut = TGet_Class(ini, GENERAL, "WarpOut", WarpOut);
		WarpAway = TGet_Class(ini, GENERAL, "WarpAway", WarpAway);
		ChronoSparkle1 = TGet_Class(ini, GENERAL, "ChronoSparkle1", ChronoSparkle1);
		Parachute = TGet_Class(ini, GENERAL, "Parachute", Parachute);
		BombParachute = TGet_Class(ini, GENERAL, "BombParachute", BombParachute);
		MoveFlash = TGet_Class(ini, GENERAL, "MoveFlash", MoveFlash);
		Behind = TGet_Class(ini, GENERAL, "Behind", Behind);
		DefaultMirageDisguises = TGet_TypeList<TerrainTypeClass>(ini, GENERAL, "DefaultMirageDisguises", DefaultMirageDisguises);
		InfantryBlinkDisguiseTime = ini.Get_Int(GENERAL, "InfantryBlinkDisguiseTime", InfantryBlinkDisguiseTime);
		DisabledDisguiseDetectionPercent = ini.Get_IntList(GENERAL, "DisabledDisguiseDetectionPercent", DisabledDisguiseDetectionPercent);
		GuardAreaTargetingDelay = ini.Get_Int(GENERAL, "GuardAreaTargetingDelay", GuardAreaTargetingDelay);
		NormalTargetingDelay = ini.Get_Int(GENERAL, "NormalTargetingDelay", NormalTargetingDelay);
		if (ini.Is_Present(GENERAL, "KeepWarheadVerses")) {
			IsKeepWarheadVersesSet = true;
			IsKeepWarheadVerses = ini.Get_Bool(GENERAL, "KeepWarheadVerses", IsKeepWarheadVerses);
		}
		IsKeepWarheadVerses = WarheadRules::Keeps_Warhead_Verses(IsKeepWarheadVersesSet, IsKeepWarheadVerses, Armor_Type_Count() - ARMOR_COUNT);
		if (ini.Is_Present(GENERAL, "MoveToCellWide")) {
			IsMoveToCellWideSet = true;
			IsMoveToCellWide = ini.Get_Bool(GENERAL, "MoveToCellWide", IsMoveToCellWide);
		}
		IsMoveToCellWide = Move_To_Cell_Is_Wide(IsMoveToCellWideSet, IsMoveToCellWide, Armor_Type_Count() - ARMOR_COUNT);
		if (ini.Is_Present(GENERAL, "EMEffectPulse")) {
			IsEMEffectPulseSet = true;
			IsEMEffectPulse = ini.Get_Bool(GENERAL, "EMEffectPulse", IsEMEffectPulse);
		}
		IsEMEffectPulse = WarheadRules::Makes_EMEffect_Pulse(IsEMEffectPulseSet, IsEMEffectPulse, Armor_Type_Count() - ARMOR_COUNT);
		PrismType = TGet_Class(ini, GENERAL, "PrismType", PrismType);
		PrismSupportModifier = (int)(ini.Get_Float(GENERAL, "PrismSupportModifier", PrismSupportModifier / 100.0) * 100.0 + 0.5);
		PrismSupportMax = ini.Get_Int(GENERAL, "PrismSupportMax", PrismSupportMax);
		PrismSupportDelay = ini.Get_Int(GENERAL, "PrismSupportDelay", PrismSupportDelay);
		PrismSupportDuration = ini.Get_Int(GENERAL, "PrismSupportDuration", PrismSupportDuration);
		PrismSupportScale = (int)(ini.Get_Float(GENERAL, "PrismSupportScale", PrismSupportScale / 100.0) * 100.0 + 0.5);
		AIAutoDeployFrameDelay = ini.Get_IntList(GENERAL, "AIAutoDeployFrameDelay", AIAutoDeployFrameDelay);
		AllyParaDropInf = TGet_TypeList<InfantryTypeClass>(ini, GENERAL, "AllyParaDropInf", AllyParaDropInf);
		AllyParaDropNum = ini.Get_IntList(GENERAL, "AllyParaDropNum", AllyParaDropNum);
		SovParaDropInf = TGet_TypeList<InfantryTypeClass>(ini, GENERAL, "SovParaDropInf", SovParaDropInf);
		SovParaDropNum = ini.Get_IntList(GENERAL, "SovParaDropNum", SovParaDropNum);
		YuriParaDropInf = TGet_TypeList<InfantryTypeClass>(ini, GENERAL, "YuriParaDropInf", YuriParaDropInf);
		YuriParaDropNum = ini.Get_IntList(GENERAL, "YuriParaDropNum", YuriParaDropNum);
		AmerParaDropInf = TGet_TypeList<InfantryTypeClass>(ini, GENERAL, "AmerParaDropInf", AmerParaDropInf);
		AmerParaDropNum = ini.Get_IntList(GENERAL, "AmerParaDropNum", AmerParaDropNum);
		ParadropRadius = ini.Get_Int(GENERAL, "ParadropRadius", ParadropRadius);
		ParadropInUsableArea = ini.Get_Bool(GENERAL, "ParadropInUsableArea", ParadropInUsableArea);
		LightningStormDuration = ini.Get_Int(GENERAL, "LightningStormDuration", LightningStormDuration);
		LightningStormDeferment = ini.Get_Int(GENERAL, "LightningDeferment", LightningStormDeferment);
		LightningStormDamage = ini.Get_Int(GENERAL, "LightningDamage", LightningStormDamage);
		LightningWarhead = TGet_Class(ini, GENERAL, "LightningWarhead", LightningWarhead);
		LightningHitDelay = ini.Get_Int(GENERAL, "LightningHitDelay", LightningHitDelay);
		LightningScatterDelay = ini.Get_Int(GENERAL, "LightningScatterDelay", LightningScatterDelay);
		LightningCellSpread = ini.Get_Int(GENERAL, "LightningCellSpread", LightningCellSpread);
		LightningRodRange = ini.Get_Int(GENERAL, "LightningRodRange", LightningRodRange);
		LightningSeparation = ini.Get_Int(GENERAL, "LightningSeparation", LightningSeparation);
		LightningPrintText = ini.Get_Bool(GENERAL, "LightningPrintText", LightningPrintText);
		WeatherConClouds = TGet_TypeList<AnimTypeClass>(ini, GENERAL, "WeatherConClouds", WeatherConClouds);
		WeatherConBolts = TGet_TypeList<AnimTypeClass>(ini, GENERAL, "WeatherConBolts", WeatherConBolts);
		DamageFireTypes = TGet_TypeList<AnimTypeClass>(ini, GENERAL, "DamageFireTypes", DamageFireTypes);
		WeatherConBoltExplosion = TGet_Class(ini, GENERAL, "WeatherConBoltExplosion", WeatherConBoltExplosion);
		MetallicDebris = TGet_TypeList<AnimTypeClass>(ini, GENERAL, "MetallicDebris", MetallicDebris);
		MutateExplosion = ini.Get_Bool(GENERAL, "MutateExplosion", MutateExplosion);
		MutateFriendly = ini.Get_Bool(GENERAL, "MutateFriendly", MutateFriendly);
		AnimToInfantry = TGet_TypeList<InfantryTypeClass>(ini, GENERAL, "AnimToInfantry", AnimToInfantry);
		InfantryMutate = TGet_Class(ini, GENERAL, "InfantryMutate", InfantryMutate);
		InfantryBrute = TGet_Class(ini, GENERAL, "InfantryBrute", InfantryBrute);
		ForceShieldRadius = ini.Get_Int(GENERAL, "ForceShieldRadius", ForceShieldRadius);
		ForceShieldDuration = ini.Get_Int(GENERAL, "ForceShieldDuration", ForceShieldDuration);
		ForceShieldBlackoutDuration = ini.Get_Int(GENERAL, "ForceShieldBlackoutDuration", ForceShieldBlackoutDuration);
		ForceShieldPlayFadeSoundTime = ini.Get_Int(GENERAL, "ForceShieldPlayFadeSoundTime", ForceShieldPlayFadeSoundTime);
		ForceShieldInvokeAnim = TGet_Class(ini, GENERAL, "ForceShieldInvokeAnim", ForceShieldInvokeAnim);
		DominatorFirstAnim = TGet_Class(ini, GENERAL, "DominatorFirstAnim", DominatorFirstAnim);
		DominatorSecondAnim = TGet_Class(ini, GENERAL, "DominatorSecondAnim", DominatorSecondAnim);
		DominatorFireAtPercentage = ini.Get_Int(GENERAL, "DominatorFireAtPercentage", DominatorFireAtPercentage);
		DominatorDamage = ini.Get_Int(GENERAL, "DominatorDamage", DominatorDamage);
		DominatorWarhead = TGet_Class(ini, GENERAL, "DominatorWarhead", DominatorWarhead);
		DominatorCaptureRange = ini.Get_Int(GENERAL, "DominatorCaptureRange", DominatorCaptureRange);
		AIMinorSuperReadyPercent = ini.Get_Float(GENERAL, "AIMinorSuperReadyPercent", AIMinorSuperReadyPercent);
		AISuperDefenseProbability = ini.Get_IntList(GENERAL, "AISuperDefenseProbability", AISuperDefenseProbability);
		AISuperDefenseFrames = ini.Get_Int(GENERAL, "AISuperDefenseFrames", AISuperDefenseFrames);
		AISuperDefenseDistance = ini.Get_Lepton(GENERAL, "AISuperDefenseDistance", AISuperDefenseDistance);
		AICaptureNormal = ini.Get_IntList(GENERAL, "AICaptureNormal", AICaptureNormal);
		AICaptureWounded = ini.Get_IntList(GENERAL, "AICaptureWounded", AICaptureWounded);
		AICaptureLowPower = ini.Get_IntList(GENERAL, "AICaptureLowPower", AICaptureLowPower);
		AICaptureLowMoney = ini.Get_IntList(GENERAL, "AICaptureLowMoney", AICaptureLowMoney);
		AICaptureLowMoneyMark = ini.Get_Int(GENERAL, "AICaptureLowMoneyMark", AICaptureLowMoneyMark);
		AICaptureWoundedMark = ini.Get_Float(GENERAL, "AICaptureWoundedMark", AICaptureWoundedMark);
		SmallVisceroid = TGet_Class(ini, GENERAL, "SmallVisceroid", SmallVisceroid);
		TiberiumHeal = ini.Get_Float(GENERAL, "TiberiumHeal", TiberiumHeal);
		PrerequisitePower = ini.Get_BuildingType_List(ini, GENERAL, "PrerequisitePower", PrerequisitePower);
		PrerequisiteFactory = ini.Get_BuildingType_List(ini, GENERAL, "PrerequisiteFactory", PrerequisiteFactory);
		PrerequisiteBarracks = ini.Get_BuildingType_List(ini, GENERAL, "PrerequisiteBarracks", PrerequisiteBarracks);
		PrerequisiteRadar = ini.Get_BuildingType_List(ini, GENERAL, "PrerequisiteRadar", PrerequisiteRadar);
		PrerequisiteTech = ini.Get_BuildingType_List(ini, GENERAL, "PrerequisiteTech", PrerequisiteTech);
		PrerequisiteProc = ini.Get_BuildingType_List(ini, GENERAL, "PrerequisiteProc", PrerequisiteProc);
		PrerequisiteProcAlternate = TGet_TypeList<UnitTypeClass>(ini, GENERAL, "PrerequisiteProcAlternate", PrerequisiteProcAlternate);
		PrerequisiteGDIFactory = ini.Get_BuildingType_List(ini, GENERAL, "PrerequisiteGDIFactory", PrerequisiteGDIFactory);
		PrerequisiteNodFactory = ini.Get_BuildingType_List(ini, GENERAL, "PrerequisiteNodFactory", PrerequisiteNodFactory);
		ZoomInFactor = ini.Get_Float(GENERAL, "ZoomInFactor", ZoomInFactor);
		ScriptedCameraHeight = ini.Get_Int(GENERAL, "ScriptedCameraHeight", ScriptedCameraHeight);
		MenuBattleViewHeight = ini.Get_Int(GENERAL, "MenuBattleViewHeight", MenuBattleViewHeight);
		IsRevealByHeight = ini.Get_Bool(GENERAL, "RevealByHeight", IsRevealByHeight);
		IsShroudedSubteranneanMovesAllowed = ini.Get_Bool(GENERAL, "AllowShroudedSubteranneanMoves", IsShroudedSubteranneanMovesAllowed);
		AircraftFogReveal = ini.Get_Int(GENERAL, "AircraftFogReveal", AircraftFogReveal);
		MinLowPowerProductionSpeed = ini.Get_Float(GENERAL, "MinLowPowerProductionSpeed", MinLowPowerProductionSpeed);
		MaxLowPowerProductionSpeed = Read_Rules_Single(ini, GENERAL, "MaxLowPowerProductionSpeed", MaxLowPowerProductionSpeed);
		LowPowerPenaltyModifier = ini.Get_Float(GENERAL, "LowPowerPenaltyModifier", LowPowerPenaltyModifier);
		MultipleFactory = Read_Rules_Single(ini, GENERAL, "MultipleFactory", MultipleFactory);
		MultipleFactoryCap = ini.Get_Int(GENERAL, "MultipleFactoryCap", MultipleFactoryCap);
		MaximumCheerRate = ini.Get_Int(GENERAL, "MaximumCheerRate", MaximumCheerRate);
		IsAttackCursorOnDisguise = ini.Get_Bool(GENERAL, "AttackCursorOnDisguise", IsAttackCursorOnDisguise);
		CraterLevel = ini.Get_Int(GENERAL, "CraterLevel", CraterLevel);
		TreeFlammability = ini.Get_Float(GENERAL, "TreeFlammability", TreeFlammability);
		MissileROTVar = ini.Get_Float(GENERAL, "MissileROTVar", MissileROTVar);
		MissileSpeedVar = ini.Get_Float(GENERAL, "MissileSpeedVar", MissileSpeedVar);
		ProjectileDefault.Read_General(ini, GENERAL);
		WeaponDefault.Read_General(ini, GENERAL);
		MissileSafetyAltitude = ini.Get_Int(GENERAL, "MissileSafetyAltitude", MissileSafetyAltitude);
		ApproachTargetResetMultiplier = ini.Get_Int(GENERAL, "ApproachTargetResetMultiplier", ApproachTargetResetMultiplier);
		DropPodWeapon = TGet_Class(ini, GENERAL, "DropPodWeapon", DropPodWeapon);
		if (ini.Is_Present(GENERAL, "DropPodTrailer")) {
			IsDropPodTrailerSet = true;
			DropPodTrailer = TGet_Class(ini, GENERAL, "DropPodTrailer", (AnimTypeClass *)DropPodTrailer);
		}
		DropPodHeight = ini.Get_Int(GENERAL, "DropPodHeight", DropPodHeight);
		DropPodSpeed = ini.Get_Int(GENERAL, "DropPodSpeed", DropPodSpeed);
		DropPodAngle = ini.Get_Float(GENERAL, "DropPodAngle", DropPodAngle);
		DropPodAngle = std::min(DropPodAngle, DEG_TO_RAD(67.5));
		DropPodAngle = std::max(DropPodAngle, DEG_TO_RAD(22.5));
		CrewEscape = ini.Get_Float(GENERAL, "CrewEscape", CrewEscape);
		ThreatPerOccupant = ini.Get_Int(GENERAL, "ThreatPerOccupant", ThreatPerOccupant);
		TunnelSpeed = ini.Get_Float(GENERAL, "TunnelSpeed", TunnelSpeed);
		HoverDampen = ini.Get_Float(GENERAL, "HoverDampen", HoverDampen);
		HoverBob = ini.Get_Float(GENERAL, "HoverBob", HoverBob);
		HoverHeight = ini.Get_Int(GENERAL, "HoverHeight", HoverHeight);
		HoverBoost = ini.Get_Float(GENERAL, "HoverBoost", HoverBoost);
		HoverAcceleration = ini.Get_Float(GENERAL, "HoverAcceleration", HoverAcceleration);
		HoverBrake = ini.Get_Float(GENERAL, "HoverBrake", HoverBrake);
		VeteranRatio = ini.Get_Float(GENERAL, "VeteranRatio", VeteranRatio);
		VeteranCombat = ini.Get_Float(GENERAL, "VeteranCombat", VeteranCombat);
		VeteranCritChance = ini.Get_Double(GENERAL, "VeteranCritChance", VeteranCritChance);
		VeteranSpeed = ini.Get_Float(GENERAL, "VeteranSpeed", VeteranSpeed);
		VeteranSight = ini.Get_Float(GENERAL, "VeteranSight", VeteranSight);
		VeteranArmor = ini.Get_Float(GENERAL, "VeteranArmor", VeteranArmor);
		VeteranROF = ini.Get_Float(GENERAL, "VeteranROF", VeteranROF);
		VeteranCap = ini.Get_Float(GENERAL, "VeteranCap", VeteranCap);
		ExplosiveVoxelDebris = TGet_TypeList<VoxelAnimTypeClass>(ini, GENERAL, "ExplosiveVoxelDebris", ExplosiveVoxelDebris);
		BridgeVoxelMax = ini.Get_Int(GENERAL, "BridgeVoxelMax", BridgeVoxelMax);
		TireVoxelDebris = TGet_Class(ini, GENERAL, "TireVoxelDebris", TireVoxelDebris);
		ScrapVoxelDebris = TGet_Class(ini, GENERAL, "ScrapVoxelDebris", ScrapVoxelDebris);
		CloakingStages = ini.Get_Int(GENERAL, "CloakingStages", CloakingStages);
		IceCrackingWeight = ini.Get_Float(GENERAL, "IceCrackingWeight", IceCrackingWeight);
		IceBreakingWeight = ini.Get_Float(GENERAL, "IceBreakingWeight", IceBreakingWeight);
		ShipSinkingWeight = ini.Get_Float(GENERAL, "ShipSinkingWeight", ShipSinkingWeight);
		IsAlliedWallTransparency = ini.Get_Bool("WallModel", "AlliedWallTransparency", IsAlliedWallTransparency);
		IsMissileLaunchHoldsMove = ini.Get_Bool(GENERAL, "MissileLaunchHoldsMove", IsMissileLaunchHoldsMove);
		IsAlliedSolidTransparency = ini.Get_Bool("CombatDamage", "AlliedSolidTransparency", IsAlliedSolidTransparency);
		ParachuteMaxFallRate = ini.Get_Int(GENERAL, "ParachuteMaxFallRate", ParachuteMaxFallRate);
		NoParachuteMaxFallRate = ini.Get_Int(GENERAL, "NoParachuteMaxFallRate", NoParachuteMaxFallRate);
		CliffBackImpassability = ini.Get_Int(GENERAL, "CliffBackImpassability", CliffBackImpassability);
		PlacementDelay = ini.Get_Float(GENERAL, "PlacementDelay", PlacementDelay);
		TrackedUphill = ini.Get_Float(GENERAL, "TrackedUphill", TrackedUphill);
		TrackedDownhill = ini.Get_Float(GENERAL, "TrackedDownhill", TrackedDownhill);
		WheeledUphill = ini.Get_Float(GENERAL, "WheeledUphill", WheeledUphill);
		WheeledDownhill = ini.Get_Float(GENERAL, "WheeledDownhill", WheeledDownhill);
		WindDirection = (FacingType)ini.Get_Int(GENERAL, "WindDirection", WindDirection);
		CameraRange = ini.Get_Lepton(GENERAL, "CameraRange", CameraRange);
		FlightLevel = ini.Get_Int(GENERAL, "FlightLevel", FlightLevel);
		// RepairBay keeps only the names of building types that already exist, so the list never becomes a type of its own.
		char repair_bays[128];
		if (ini.Get_String(GENERAL, "RepairBay", "", repair_bays, sizeof(repair_bays)) != 0) {
			RepairBay.Clear();
			for (char * name = strtok(repair_bays, ", \t"); name != NULL; name = strtok(NULL, ", \t")) {
				StructType const bay = BuildingTypeClass::From_Name(name);
				if (bay != STRUCT_NONE) {
					RepairBay.Add(BuildingTypes[bay]);
				}
			}
		}
		GDIGateOne = TGet_Class(ini, GENERAL, "GDIGateOne", GDIGateOne);
		GDIGateTwo = TGet_Class(ini, GENERAL, "GDIGateTwo", GDIGateTwo);
		NodGateOne = TGet_Class(ini, GENERAL, "NodGateOne", NodGateOne);
		NodGateTwo = TGet_Class(ini, GENERAL, "NodGateTwo", NodGateTwo);
		WallTower = TGet_Class(ini, GENERAL, "WallTower", WallTower);
		Shipyard = TGet_TypeList<BuildingTypeClass>(ini, GENERAL, "Shipyard", Shipyard);
		AINavalYardAdjacency = ini.Get_Int(GENERAL, "AINavalYardAdjacency", AINavalYardAdjacency);
		GDIPowerPlant = TGet_Class(ini, GENERAL, "GDIPowerPlant", GDIPowerPlant);
		GDIPowerTurbine = TGet_Class(ini, GENERAL, "GDIPowerTurbine", GDIPowerTurbine);
		NodRegularPower = TGet_Class(ini, GENERAL, "NodRegularPower", NodRegularPower);
		NodAdvancedPower = TGet_Class(ini, GENERAL, "NodAdvancedPower", NodAdvancedPower);
		ThirdPowerPlant = TGet_Class(ini, GENERAL, "ThirdPowerPlant", ThirdPowerPlant);
		GDIFirestormGenerator = TGet_Class(ini, GENERAL, "GDIFirestormGenerator", GDIFirestormGenerator);
		GDIHunterSeeker = TGet_Class(ini, GENERAL, "GDIHunterSeeker", GDIHunterSeeker);
		NodHunterSeeker = TGet_Class(ini, GENERAL, "NodHunterSeeker", NodHunterSeeker);
		BaseUnit = TGet_TypeList<UnitTypeClass>(ini, GENERAL, "BaseUnit", BaseUnit);
		HarvesterUnit = TGet_TypeList<UnitTypeClass>(ini, GENERAL, "HarvesterUnit", HarvesterUnit);
		PadAircraft = TGet_TypeList<AircraftTypeClass>(ini, GENERAL, "PadAircraft", PadAircraft);
		Paratrooper = TGet_Class(ini, GENERAL, "Paratrooper", Paratrooper);
		SecretInfantry = TGet_TypeList<InfantryTypeClass>(ini, GENERAL, "SecretInfantry", SecretInfantry);
		SecretUnits = TGet_TypeList<UnitTypeClass>(ini, GENERAL, "SecretUnits", SecretUnits);
		SecretBuildings = TGet_TypeList<BuildingTypeClass>(ini, GENERAL, "SecretBuildings", SecretBuildings);
		Disguise = TGet_Class(ini, GENERAL, "Disguise", Disguise);
		AlliedDisguise = TGet_Class(ini, GENERAL, "AlliedDisguise", AlliedDisguise);
		SovietDisguise = TGet_Class(ini, GENERAL, "SovietDisguise", SovietDisguise);
		ThirdDisguise = TGet_Class(ini, GENERAL, "ThirdDisguise", ThirdDisguise);
		Engineer = TGet_Class(ini, GENERAL, "Engineer", Engineer);
		Technician = TGet_Class(ini, GENERAL, "Technician", Technician);
		Pilot = TGet_Class(ini, GENERAL, "Pilot", Pilot);
		AlliedCrew = TGet_Class(ini, GENERAL, "AlliedCrew", AlliedCrew);
		SovietCrew = TGet_Class(ini, GENERAL, "SovietCrew", SovietCrew);
		ThirdCrew = TGet_Class(ini, GENERAL, "ThirdCrew", ThirdCrew);
		IsCurleyShuffle = ini.Get_Bool(GENERAL, "CurleyShuffle", IsCurleyShuffle);
		IsMultiMCV = ini.Get_Bool(GENERAL, "MultiMCV", IsMultiMCV);
		IsRecheckPrerequisites = ini.Get_Bool(GENERAL, "RecheckPrerequisites", IsRecheckPrerequisites);
		IsLargeSidebarStrips = ini.Get_Bool(GENERAL, "LargeSidebarStrips", IsLargeSidebarStrips);
		IsUseCameoSortOrder = ini.Get_Bool(GENERAL, "UseCameoSortOrder", IsUseCameoSortOrder);
		IsSortCameoByName = ini.Get_Bool(GENERAL, "SortCameoByName", IsSortCameoByName);
		AircraftWaypointReload = ini.Get_Bool(GENERAL, "AircraftWaypointReload", AircraftWaypointReload);
		WaypointAttackFromFirst = ini.Get_Bool(GENERAL, "WaypointAttackFromFirst", WaypointAttackFromFirst);
		PathUnrestrictedFallback = ini.Get_Bool(GENERAL, "PathUnrestrictedFallback", PathUnrestrictedFallback);
		IsFineDifficulty = ini.Get_Bool(GENERAL, "FineDiffControl", IsFineDifficulty);
		TeamDelays = ini.Get_IntList(GENERAL, "TeamDelays", TeamDelays);
		IsFirestormTriggerHumans = ini.Get_Bool(GENERAL, "FirestormTriggerHumans", IsFirestormTriggerHumans);
		IsTeamRetaliate = ini.Get_Bool(GENERAL, "TeamRetaliate", IsTeamRetaliate);
		IsAIAttackModesFire = ini.Get_Bool(GENERAL, "AIAttackModesFire", IsAIAttackModesFire);
		IsReadLateTypes = ini.Get_Bool(GENERAL, "ReadLateTypes", IsReadLateTypes);
		IsAirstrikeRechargeAnyTarget = ini.Get_Bool(GENERAL, "AirstrikeRechargeAnyTarget", IsAirstrikeRechargeAnyTarget);
		AlliedBaseDefenseCounts = ini.Get_IntList(GENERAL, "AlliedBaseDefenseCounts", AlliedBaseDefenseCounts);
		SovietBaseDefenseCounts = ini.Get_IntList(GENERAL, "SovietBaseDefenseCounts", SovietBaseDefenseCounts);
		ThirdBaseDefenseCounts = ini.Get_IntList(GENERAL, "ThirdBaseDefenseCounts", ThirdBaseDefenseCounts);
		AIExtraRefineries = ini.Get_IntList(GENERAL, "AIExtraRefineries", AIExtraRefineries);
		AISlaveMinerNumber = ini.Get_IntList(GENERAL, "AISlaveMinerNumber", AISlaveMinerNumber);
		AIRestrictReplaceTime = ini.Get_Int(GENERAL, "AIRestrictReplaceTime", AIRestrictReplaceTime);
		MaximumBuildingPlacementFailures = ini.Get_Int(GENERAL, "MaximumBuildingPlacementFailures", MaximumBuildingPlacementFailures);
		AIPickWallDefensePercent = ini.Get_IntList(GENERAL, "AIPickWallDefensePercent", AIPickWallDefensePercent);
		HarvestersPerRefinery = ini.Get_IntList(GENERAL, "HarvestersPerRefinery", HarvestersPerRefinery);
		AIHateDelays = ini.Get_IntList(GENERAL, "AIHateDelays", AIHateDelays);
		AIAlternateProductionCreditCutoff = ini.Get_Int(GENERAL, "AIAlternateProductionCreditCutoff", AIAlternateProductionCreditCutoff);
		AIUseTurbineUpgradeChance = ini.Get_Float(GENERAL, "AIUseTurbineUpgradeProbability", AIUseTurbineUpgradeChance);
		NodAIBuildsWalls = ini.Get_Bool(GENERAL, "NodAIBuildsWalls", NodAIBuildsWalls);
		AIBuildsWalls = ini.Get_Bool(GENERAL, "AIBuildsWalls", AIBuildsWalls);

		// The first two sides take the GDI and Nod keys as each file sets them, before the side's
		// own section in that file overrides.
		if (Sides.Count() > 0) {
			SideClass * first = Sides[0];
			if (ini.Is_Present(GENERAL, "GDIPowerPlant")) first->RegularPowerPlant = GDIPowerPlant;
			if (ini.Is_Present(GENERAL, "GDIPowerTurbine")) first->PowerTurbine = GDIPowerTurbine;
			if (ini.Is_Present(GENERAL, "GDIHunterSeeker")) first->HunterSeeker = GDIHunterSeeker;
			if (ini.Is_Present(GENERAL, "WallTower")) {
				first->AIWallTowers.Clear();
				if (WallTower != NULL) first->AIWallTowers.Add(WallTower);
			}
		}
		if (Sides.Count() > 1) {
			SideClass * second = Sides[1];
			if (ini.Is_Present(GENERAL, "NodRegularPower")) second->RegularPowerPlant = NodRegularPower;
			if (ini.Is_Present(GENERAL, "NodAdvancedPower")) second->AdvancedPowerPlant = NodAdvancedPower;
			if (ini.Is_Present(GENERAL, "NodHunterSeeker")) second->HunterSeeker = NodHunterSeeker;
			if (ini.Is_Present(GENERAL, "NodAIBuildsWalls")) second->IsAIBuildsWalls = NodAIBuildsWalls;
		}
		if (Sides.Count() > 2) {
			if (ini.Is_Present(GENERAL, "ThirdPowerPlant")) Sides[2]->RegularPowerPlant = ThirdPowerPlant;
		}
		FillEarliestTeamProbability = ini.Get_IntList(GENERAL, "FillEarliestTeamProbability", FillEarliestTeamProbability);
		MinimumAIDefensiveTeams = ini.Get_IntList(GENERAL, "MinimumAIDefensiveTeams", MinimumAIDefensiveTeams);
		MaximumAIDefensiveTeams = ini.Get_IntList(GENERAL, "MaximumAIDefensiveTeams", MaximumAIDefensiveTeams);
		TotalAITeamCap = ini.Get_IntList(GENERAL, "TotalAITeamCap", TotalAITeamCap);
		UseMinDefenseRule = ini.Get_Bool(GENERAL, "UseMinDefenseRule", UseMinDefenseRule);
		DissolveUnfilledTeamDelay = ini.Get_Int(GENERAL, "DissolveUnfilledTeamDelay", DissolveUnfilledTeamDelay);
		MultiplayerAICreditMultipliers = ini.Get_IntList(GENERAL, "MultiplayerAICM", MultiplayerAICreditMultipliers);
		AIIonCannonConYardValue = ini.Get_IntList(GENERAL, "AIIonCannonConYardValue", AIIonCannonConYardValue);
		AIIonCannonWarFactoryValue = ini.Get_IntList(GENERAL, "AIIonCannonWarFactoryValue", AIIonCannonWarFactoryValue);
		AIIonCannonPowerValue = ini.Get_IntList(GENERAL, "AIIonCannonPowerValue", AIIonCannonPowerValue);
		AIIonCannonEngineerValue = ini.Get_IntList(GENERAL, "AIIonCannonEngineerValue", AIIonCannonEngineerValue);
		AIIonCannonThiefValue = ini.Get_IntList(GENERAL, "AIIonCannonThiefValue", AIIonCannonThiefValue);
		AIIonCannonHarvesterValue = ini.Get_IntList(GENERAL, "AIIonCannonHarvesterValue", AIIonCannonHarvesterValue);
		AIIonCannonMCVValue = ini.Get_IntList(GENERAL, "AIIonCannonMCVValue", AIIonCannonMCVValue);
		AIIonCannonAPCValue = ini.Get_IntList(GENERAL, "AIIonCannonAPCValue", AIIonCannonAPCValue);
		AIIonCannonBaseDefenseValue = ini.Get_IntList(GENERAL, "AIIonCannonBaseDefenseValue", AIIonCannonBaseDefenseValue);
		AIIonCannonPlugValue = ini.Get_IntList(GENERAL, "AIIonCannonPlugValue", AIIonCannonPlugValue);
		AIIonCannonHelipadValue = ini.Get_IntList(GENERAL, "AIIonCannonHelipadValue", AIIonCannonHelipadValue);
		AIIonCannonTempleValue = ini.Get_IntList(GENERAL, "AIIonCannonTempleValue", AIIonCannonTempleValue);
		AIIonCannonTechCenterValue = ini.Get_IntList(GENERAL, "AIIonCannonTechCenterValue", AIIonCannonTechCenterValue);
		CloakDelay = ini.Get_Float(GENERAL, "CloakDelay", CloakDelay);
		GameSpeedBias = ini.Get_Float(GENERAL, "GameSpeedBias", GameSpeedBias);
		NervousBias = ini.Get_Float(GENERAL, "BaseBias", NervousBias);
		IsSeparate = ini.Get_Bool(GENERAL, "SeparateAircraft", IsSeparate);
		BaseDefenseDelay = ini.Get_Float(GENERAL, "BaseDefenseDelay", BaseDefenseDelay);
		SuspendPriority = ini.Get_Int(GENERAL, "SuspendPriority", SuspendPriority);
		SuspendDelay = ini.Get_Float(GENERAL, "SuspendDelay", SuspendDelay);
		AlliedSurvivorDivisor = ini.Get_Int(GENERAL, "AlliedSurvivorDivisor", AlliedSurvivorDivisor);
		SovietSurvivorDivisor = ini.Get_Int(GENERAL, "SovietSurvivorDivisor", SovietSurvivorDivisor);
		ThirdSurvivorDivisor = ini.Get_Int(GENERAL, "ThirdSurvivorDivisor", ThirdSurvivorDivisor);
		ReloadRate = ini.Get_Float(GENERAL, "ReloadRate", ReloadRate);
		BuildupTime = ini.Get_Float(GENERAL, "BuildupTime", BuildupTime);
		HarvesterDumpRate = ini.Get_Float(GENERAL, "HarvesterDumpRate", HarvesterDumpRate);
		HarvesterLoadRate = ini.Get_Int(GENERAL, "HarvesterLoadRate", HarvesterLoadRate);
		IsHarvesterScanAfterUnload = ini.Get_Bool(GENERAL, "HarvesterScanAfterUnload", IsHarvesterScanAfterUnload);
		IsDecloakDamagedTargets = ini.Get_Bool(GENERAL, "DecloakDamagedTargets", IsDecloakDamagedTargets);
		IsAmphibiousUnload = ini.Get_Bool(GENERAL, "AmphibiousUnload", IsAmphibiousUnload);
		IsNoQueueUpToUnload = ini.Get_Bool(GENERAL, "NoQueueUpToUnload", IsNoQueueUpToUnload);
		IsExtendedAircraftMissions = ini.Get_Bool(GENERAL, "ExtendedAircraftMissions", IsExtendedAircraftMissions);
		ExtendedAircraftMissionsUnlandDamage = ini.Get_Int(GENERAL, "ExtendedAircraftMissions.UnlandDamage", ExtendedAircraftMissionsUnlandDamage);
		IsNoQueueUpToEnter = ini.Get_Bool(GENERAL, "NoQueueUpToEnter", IsNoQueueUpToEnter);
		NoQueueUpToEnterBoardDistance = ini.Get_Int(GENERAL, "NoQueueUpToEnter.BoardDistance", NoQueueUpToEnterBoardDistance);
		IsAmphibiousEnter = ini.Get_Bool(GENERAL, "AmphibiousEnter", IsAmphibiousEnter);
		IsAttackMoveAggressive = ini.Get_Bool(GENERAL, "AttackMove.Aggressive", IsAttackMoveAggressive);
		IsAttackMoveUpdateTarget = ini.Get_Bool(GENERAL, "AttackMove.UpdateTarget", IsAttackMoveUpdateTarget);
		IsAttackMoveIgnoreWeaponCheck = ini.Get_Bool(GENERAL, "AttackMove.IgnoreWeaponCheck", IsAttackMoveIgnoreWeaponCheck);
		IsApproachTargetStopWhenInRange = ini.Get_Bool(GENERAL, "AttackMove.StopWhenTargetAcquired", IsApproachTargetStopWhenInRange);
		IsApproachTargetStopWhenInRange = ini.Get_Bool(GENERAL, "ApproachTarget.StopWhenInRange", IsApproachTargetStopWhenInRange);
		if (ini.Is_Present(GENERAL, "AIAttackMoveTargetingDelay")) {
			AIAttackMoveTargetingDelay = std::max(0, ini.Get_Int(GENERAL, "AIAttackMoveTargetingDelay", 0));
		}
		if (ini.Is_Present(GENERAL, "PlayerAttackMoveTargetingDelay")) {
			PlayerAttackMoveTargetingDelay = std::max(0, ini.Get_Int(GENERAL, "PlayerAttackMoveTargetingDelay", 0));
		}
		IsPromoteIncludeSpawns = ini.Get_Bool(GENERAL, "Promote.IncludeSpawns", IsPromoteIncludeSpawns);
		IsOpenToppedIgnoreRangefinding = ini.Get_Bool(GENERAL, "OpenTopped.IgnoreRangefinding", IsOpenToppedIgnoreRangefinding);
		IsOpenToppedUseTransportRangeModifiers = ini.Get_Bool(GENERAL, "OpenTopped.UseTransportRangeModifiers", IsOpenToppedUseTransportRangeModifiers);
		IsOpenToppedCheckTransportDisableWeapons = ini.Get_Bool(GENERAL, "OpenTopped.CheckTransportDisableWeapons", IsOpenToppedCheckTransportDisableWeapons);
		IsMindControlIgnoreSize = ini.Get_Bool(GENERAL, "MindControl.IgnoreSize", IsMindControlIgnoreSize);
		MindControlLinkVisibleToHouse = Get_Affected_Houses(ini, GENERAL, "MindControlLink.VisibleToHouse", MindControlLinkVisibleToHouse);
		IsMultiMindControlReleaseVictim = ini.Get_Bool(GENERAL, "MultiMindControl.ReleaseVictim", IsMultiMindControlReleaseVictim);
		IsBuildingTypeSelectable = ini.Get_Bool(GENERAL, "BuildingTypeSelectable", IsBuildingTypeSelectable);
		IsAttachEffectReplaceLongerDuration = ini.Get_Bool(GENERAL, "AttachEffect.ReplaceLongerDuration", IsAttachEffectReplaceLongerDuration);
		IsDiscardOnSequencesImmediate = ini.Get_Bool(GENERAL, "DiscardOn.Sequences.Immediate", IsDiscardOnSequencesImmediate);
		IsDiscardOnMoveBasedOnDestination = ini.Get_Bool(GENERAL, "DiscardOn.MoveBasedOnDestination", IsDiscardOnMoveBasedOnDestination);
		IsDiscardOnConsiderHarvestingAsStationary = ini.Get_Bool(GENERAL, "DiscardOn.ConsiderHarvestingAsStationary", IsDiscardOnConsiderHarvestingAsStationary);
		IsAttachEffectsAttachOnOwnerChange = ini.Get_Bool(GENERAL, "AttachEffects.AttachOnOwnerChange", IsAttachEffectsAttachOnOwnerChange);
		IsForceWeaponInRangeTechnoOnly = ini.Get_Bool(GENERAL, "ForceWeapon.InRange.TechnoOnly", IsForceWeaponInRangeTechnoOnly);
		IsForceWeaponInRangeApplyRangeModifiers = ini.Get_Bool(GENERAL, "ForceWeapon.InRange.ApplyRangeModifiers", IsForceWeaponInRangeApplyRangeModifiers);
		IsForceAAWeaponInRangeApplyRangeModifiers = ini.Get_Bool(GENERAL, "ForceAAWeapon.InRange.ApplyRangeModifiers", IsForceAAWeaponInRangeApplyRangeModifiers);
		IsBuildingProductionQueue = ini.Get_Bool(GENERAL, "BuildingProductionQueue", IsBuildingProductionQueue);
		IsExplodesKillPassengers = ini.Get_Bool(GENERAL, "Explodes.KillPassengers", IsExplodesKillPassengers);
		BuildSpeedBias = ini.Get_Float(GENERAL, "BuildSpeed", BuildSpeedBias);
		MessageSilosNeeded = ini.Get_String(GENERAL, "Message.SilosNeeded", MessageSilosNeeded.c_str());
		DamageDelay = ini.Get_Float(GENERAL, "DamageDelay", DamageDelay);
		IsDegradeEnabled = ini.Get_Bool(GENERAL, "Degrade.Enabled", IsDegradeEnabled);
		DegradePercentage = ini.Get_Float(GENERAL, "Degrade.Percentage", DegradePercentage);
		DegradeAmountNormal = ini.Get_Int(GENERAL, "Degrade.AmountNormal", DegradeAmountNormal);
		DegradeAmountConsumer = ini.Get_Int(GENERAL, "Degrade.AmountConsumer", DegradeAmountConsumer);
		GrowthRate = ini.Get_Float(GENERAL, "GrowthRate", GrowthRate);
		RefundPercent = ini.Get_Float(GENERAL, "RefundPercent", RefundPercent);
		RepairPercent = ini.Get_Float(GENERAL, "RepairPercent", RepairPercent);
		RepairStep = ini.Get_Int(GENERAL, "RepairStep", RepairStep);
		IRepairStep = ini.Get_Int(GENERAL, "IRepairStep", IRepairStep);
		URepairStep = ini.Get_Int(GENERAL, "URepairStep", URepairStep);
		CampaignMoneyDeltaEasy = ini.Get_Int(GENERAL, "CampaignMoneyDeltaEasy", CampaignMoneyDeltaEasy);
		CampaignMoneyDeltaHard = ini.Get_Int(GENERAL, "CampaignMoneyDeltaHard", CampaignMoneyDeltaHard);
		RepairRate = ini.Get_Float(GENERAL, "RepairRate", RepairRate);
		URepairRate = ini.Get_Float(GENERAL, "URepairRate", URepairRate);
		IRepairRate = ini.Get_Float(GENERAL, "IRepairRate", IRepairRate);
		SelfHealStep = ini.Get_Int(GENERAL, "SelfHealStep", SelfHealStep);
		SelfHealRate = ini.Get_Float(GENERAL, "SelfHealRate", SelfHealRate);
		SelfHealCap = ini.Get_Float(GENERAL, "SelfHealCap", SelfHealCap);
		StrayDistance = ini.Get_Lepton(GENERAL, "Stray", StrayDistance);
		RelaxedStrayDistance = ini.Get_Lepton(GENERAL, "RelaxedStray", RelaxedStrayDistance);
		GuardModeStrayDistance = ini.Get_Lepton(GENERAL, "GuardModeStray", GuardModeStrayDistance);
		CloseEnoughDistance = ini.Get_Lepton(GENERAL, "CloseEnough", CloseEnoughDistance);
		IsBlendedFog = ini.Get_Bool(GENERAL, "BlendedFog", IsBlendedFog);
		AttackingAircraftSightRange = ini.Get_Int(GENERAL, "AttackingAircraftSightRange", AttackingAircraftSightRange);
		LeptonsPerSightIncrease = ini.Get_Int(GENERAL, "LeptonsPerSightIncrease", LeptonsPerSightIncrease);
		TiberiumTransmogrify = ini.Get_Int(GENERAL, "TiberiumTransmogrify", TiberiumTransmogrify);
		IsTiberiumSpreadFix = ini.Get_Bool(GENERAL, "TiberiumSpreadFix", IsTiberiumSpreadFix);
		IsTiberiumDamageEnabled = ini.Get_Bool(GENERAL, "TiberiumDamageEnabled", IsTiberiumDamageEnabled);
		IsTiberiumHealEnabled = ini.Get_Bool(GENERAL, "TiberiumHealEnabled", IsTiberiumHealEnabled);
		LightningFrequency = int(ini.Get_Float(GENERAL, "IonLightningFrequency", LightningFrequency / 10) * 10);
		LightningRandomness = ini.Get_Int(GENERAL, "IonLightningRandomness", LightningRandomness);
		LightningDamage = ini.Get_Int(GENERAL, "IonLightningDamage", LightningDamage);
		LightningDuration = ini.Get_Int(GENERAL, "IonStormDuration", LightningDuration);
		LightningDeferment = ini.Get_Int(GENERAL, "IonStormWarning", LightningDeferment);
		IonStormWarhead = TGet_Class(ini, GENERAL, "IonStormWarhead", IonStormWarhead);
		SpotlightMovementRadius = ini.Get_Int(GENERAL, "SpotlightMovementRadius", SpotlightMovementRadius);
		SpotlightLocationRadius = ini.Get_Int(GENERAL, "SpotlightLocationRadius", SpotlightLocationRadius);
		SpotlightSpeed = ini.Get_Float(GENERAL, "SpotlightSpeed", SpotlightSpeed);
		SpotlightAcceleration = ini.Get_Float(GENERAL, "SpotlightAcceleration", SpotlightAcceleration);
		SpotlightAngle = ini.Get_Float(GENERAL, "SpotlightAngle", SpotlightAngle);
		SpotlightRadius = ini.Get_Int(GENERAL, "SpotlightRadius", SpotlightRadius);
		RevealTriggerRadius = ini.Get_Int(GENERAL, "RevealTriggerRadius", RevealTriggerRadius);
		ChargeToDrainRatio = ini.Get_Float(GENERAL, "ChargeToDrainRatio", ChargeToDrainRatio);
		DamageToFirestormDamageCoefficient = ini.Get_Float(GENERAL, "DamageToFirestormDamageCoefficient", DamageToFirestormDamageCoefficient);
		WallBuildSpeedCoefficient = ini.Get_Float(GENERAL, "WallBuildSpeedCoefficient", WallBuildSpeedCoefficient);
		WorstLowPowerBuildRateCoefficient = ini.Get_Float(GENERAL, "WorstLowPowerBuildRateCoefficient", WorstLowPowerBuildRateCoefficient);
		BestLowPowerBuildRateCoefficient = ini.Get_Float(GENERAL, "BestLowPowerBuildRateCoefficient", BestLowPowerBuildRateCoefficient);
		ConditionYellowSparkingProbability = ini.Get_Float(GENERAL, "ConditionYellowSparkingProbability", ConditionYellowSparkingProbability);
		ConditionRedSparkingProbability = ini.Get_Float(GENERAL, "ConditionRedSparkingProbability", ConditionRedSparkingProbability);
		AITriggerSuccessWeightDelta = ini.Get_Float(GENERAL, "AITriggerSuccessWeightDelta", AITriggerSuccessWeightDelta);
		AITriggerFailureWeightDelta = ini.Get_Float(GENERAL, "AITriggerFailureWeightDelta", AITriggerFailureWeightDelta);
		AITriggerTrackRecordCoefficient = ini.Get_Float(GENERAL, "AITriggerTrackRecordCoefficient", AITriggerTrackRecordCoefficient);
		WeedCapacity = ini.Get_Int(GENERAL, "WeedCapacity", WeedCapacity);
		FlashFrameTime = ini.Get_Int(GENERAL, "FlashFrameTime", FlashFrameTime);
		RadarCombatFlashTime = ini.Get_Int(GENERAL, "RadarCombatFlashTime", RadarCombatFlashTime);
		RadarEventSpeed = (float)ini.Get_Float(GENERAL, "RadarEventSpeed", RadarEventSpeed);
		RadarEventRotationSpeed = (float)ini.Get_Float(GENERAL, "RadarEventRotationSpeed", RadarEventRotationSpeed);
		RadarEventSuppressionDistances = ini.Get_IntList(GENERAL, "RadarEventSuppressionDistances", RadarEventSuppressionDistances);
		RadarEventVisibilityDurations = ini.Get_IntList(GENERAL, "RadarEventVisibilityDurations", RadarEventVisibilityDurations);
		RadarEventDurations = ini.Get_IntList(GENERAL, "RadarEventDurations", RadarEventDurations);
		RadarEventMinRadius = ini.Get_Int(GENERAL, "RadarEventMinRadius", RadarEventMinRadius);
		RadarEventColorSpeed = (float)ini.Get_Float(GENERAL, "RadarEventColorSpeed", RadarEventColorSpeed);
		HunterSeekerDetonateProximity = ini.Get_Int(GENERAL, "HunterSeekerDetonateProximity", HunterSeekerDetonateProximity);
		HunterSeekerDescendProximity = ini.Get_Int(GENERAL, "HunterSeekerDescendProximity", HunterSeekerDescendProximity);
		HunterSeekerDescentSpeed = ini.Get_Int(GENERAL, "HunterSeekerDescentSpeed", HunterSeekerDescentSpeed);
		HunterSeekerAscentSpeed = ini.Get_Int(GENERAL, "HunterSeekerAscentSpeed", HunterSeekerAscentSpeed);
		HunterSeekerEmergeSpeed = ini.Get_Int(GENERAL, "HunterSeekerEmergeSpeed", HunterSeekerEmergeSpeed);
		MyEffectivenessCoefficientDefault = ini.Get_Float(GENERAL, "MyEffectivenessCoefficientDefault", MyEffectivenessCoefficientDefault);
		TargetEffectivenessCoefficientDefault = ini.Get_Float(GENERAL, "TargetEffectivenessCoefficientDefault", TargetEffectivenessCoefficientDefault);
		TargetSpecialThreatCoefficientDefault = ini.Get_Float(GENERAL, "TargetSpecialThreatCoefficientDefault", TargetSpecialThreatCoefficientDefault);
		TargetStrengthCoefficientDefault = ini.Get_Float(GENERAL, "TargetStrengthCoefficientDefault", TargetStrengthCoefficientDefault);
		TargetDistanceCoefficientDefault = ini.Get_Float(GENERAL, "TargetDistanceCoefficientDefault", TargetDistanceCoefficientDefault);
		DumbMyEffectivenessCoefficient = ini.Get_Float(GENERAL, "DumbMyEffectivenessCoefficient", DumbMyEffectivenessCoefficient);
		DumbTargetEffectivenessCoefficient = ini.Get_Float(GENERAL, "DumbTargetEffectivenessCoefficient", DumbTargetEffectivenessCoefficient);
		DumbTargetSpecialThreatCoefficient = ini.Get_Float(GENERAL, "DumbTargetSpecialThreatCoefficient", DumbTargetSpecialThreatCoefficient);
		DumbTargetStrengthCoefficient = ini.Get_Float(GENERAL, "DumbTargetStrengthCoefficient", DumbTargetStrengthCoefficient);
		DumbTargetDistanceCoefficient = ini.Get_Float(GENERAL, "DumbTargetDistanceCoefficient", DumbTargetDistanceCoefficient);
		EnemyHouseThreatBonus = ini.Get_Float(GENERAL, "EnemyHouseThreatBonus", EnemyHouseThreatBonus);
		VeinholeMonsterStrength = ini.Get_Int(GENERAL, "VeinholeMonsterStrength", VeinholeMonsterStrength);
		MaxVeinholeGrowth = ini.Get_Int(GENERAL, "MaxVeinholeGrowth", MaxVeinholeGrowth);
		VeinholeGrowthRate = ini.Get_Int(GENERAL, "VeinholeGrowthRate", VeinholeGrowthRate);
		VeinholeShrinkRate = ini.Get_Int(GENERAL, "VeinholeShrinkRate", VeinholeShrinkRate);
		VeinDamage = ini.Get_Int(GENERAL, "VeinDamage", VeinDamage);
		VeinholeTypeClass = TGet_Class(ini, GENERAL, "VeinholeTypeClass", VeinholeTypeClass);
		MaximumQueuedObjects = ini.Get_Int(GENERAL, "MaximumQueuedObjects", MaximumQueuedObjects);
		MaxWaypointPathLength = ini.Get_Int(GENERAL, "MaxWaypointPathLength", MaxWaypointPathLength);
		TreeStrength = ini.Get_Int(GENERAL, "TreeStrength", TreeStrength);
		OverlayExplodeThreshold = ini.Get_Int(GENERAL, "OverlayExplodeThreshold", OverlayExplodeThreshold);
		DropPodInfantryMinimum = ini.Get_Int(GENERAL, "DropPodInfantryMinimum", DropPodInfantryMinimum);
		// Ares names the squad bounds DropPodMinimum and DropPodMaximum; the Ares name wins when both are written.
		DropPodInfantryMinimum = ini.Get_Int(GENERAL, "DropPodMinimum", DropPodInfantryMinimum);
		DropPodInfantryMaximum = ini.Get_Int(GENERAL, "DropPodInfantryMaximum", DropPodInfantryMaximum);
		DropPodInfantryMaximum = ini.Get_Int(GENERAL, "DropPodMaximum", DropPodInfantryMaximum);
		DropPodTypes = SuperKeyParse::Text_Or(ini.Get_String(GENERAL, "DropPodTypes"), DropPodTypes);
		LevitateLocomotionClass::Read_INI(ini);
		EngineerCaptureLevel = (float)ini.Get_Float(GENERAL, "EngineerCaptureLevel", EngineerCaptureLevel);
		EngineerDamage = (float)ini.Get_Float(GENERAL, "EngineerDamage", EngineerDamage);
		IsEngineerAlwaysCaptureTech = ini.Get_Bool(GENERAL, "EngineerAlwaysCaptureTech", IsEngineerAlwaysCaptureTech);
		IsRepairStopOnInsufficientFunds = ini.Get_Bool(GENERAL, "RepairStopOnInsufficientFunds", IsRepairStopOnInsufficientFunds);
		IsTogglePowerAllowed = ini.Get_Bool(GENERAL, "TogglePowerAllowed", IsTogglePowerAllowed);
		IsUnitsUnsellable = ini.Get_Bool(GENERAL, "UnitsUnsellable", IsUnitsUnsellable);
		IsDamageAirConsiderBridges = ini.Get_Bool(GENERAL, "DamageAirConsiderBridges", IsDamageAirConsiderBridges);
		IsTypeSelectUseDeploy = ini.Get_Bool(GENERAL, "TypeSelectUseDeploy", IsTypeSelectUseDeploy);
		IsEnemyWrench = ini.Get_Bool(GENERAL, "EnemyWrench", IsEnemyWrench);
		TalkBubbleTime = int(TIMER_SECOND * ini.Get_Float(GENERAL, "TalkBubbleTime", TalkBubbleTime * (1.0f/TIMER_SECOND)));
		TiberiumShortScan = ini.Get_Lepton(GENERAL, "TiberiumShortScan", TiberiumShortScan);
		TiberiumLongScan = ini.Get_Lepton(GENERAL, "TiberiumLongScan", TiberiumLongScan);
		HarvesterTooFarDistance = ini.Get_Int(GENERAL, "HarvesterTooFarDistance", HarvesterTooFarDistance);
		ChronoHarvTooFarDistance = ini.Get_Int(GENERAL, "ChronoHarvTooFarDistance", ChronoHarvTooFarDistance);
		ChronoDelay = ini.Get_Int(GENERAL, "ChronoDelay", ChronoDelay);
		ChronoReinfDelay = ini.Get_Int(GENERAL, "ChronoReinfDelay", ChronoReinfDelay);
		ChronoTrigger = ini.Get_Bool(GENERAL, "ChronoTrigger", ChronoTrigger);
		ChronoDistanceFactor = ini.Get_Int(GENERAL, "ChronoDistanceFactor", ChronoDistanceFactor);
		ChronoMinimumDelay = ini.Get_Int(GENERAL, "ChronoMinimumDelay", ChronoMinimumDelay);
		ChronoRangeMinimum = ini.Get_Int(GENERAL, "ChronoRangeMinimum", ChronoRangeMinimum);
		ChronoErasedSuperWeapons = ini.Get_Bool(GENERAL, "ChronoErasedSuperWeapons", ChronoErasedSuperWeapons);
		UndeployScattersInfantry = ini.Get_Bool(GENERAL, "UndeployScattersInfantry", UndeployScattersInfantry);
		IsHouseDoesNotOwnAtMost = ini.Get_Bool(GENERAL, "HouseDoesNotOwnAtMost", IsHouseDoesNotOwnAtMost);
		AISafeDistance = ini.Get_Int(GENERAL, "AISafeDistance", AISafeDistance);
		AIFriendlyDistance = ini.Get_Int(GENERAL, "AIFriendlyDistance", AIFriendlyDistance);
		PurifierBonus = ini.Get_Float(GENERAL, "PurifierBonus", PurifierBonus);
		AIVirtualPurifiers = ini.Get_IntList(GENERAL, "AIVirtualPurifiers", AIVirtualPurifiers);
		SpyPowerBlackout = ini.Get_Int(GENERAL, "SpyPowerBlackout", SpyPowerBlackout);
		SpyMoneyStealPercent = ini.Get_Float(GENERAL, "SpyMoneyStealPercent", SpyMoneyStealPercent);
		SelfHealInfantryFrames = ini.Get_Int(GENERAL, "SelfHealInfantryFrames", SelfHealInfantryFrames);
		SelfHealInfantryAmount = ini.Get_Int(GENERAL, "SelfHealInfantryAmount", SelfHealInfantryAmount);
		SelfHealUnitFrames = ini.Get_Int(GENERAL, "SelfHealUnitFrames", SelfHealUnitFrames);
		SelfHealUnitAmount = ini.Get_Int(GENERAL, "SelfHealUnitAmount", SelfHealUnitAmount);
		DeadBodies = TGet_TypeList<AnimTypeClass>(ini, GENERAL, "DeadBodies", DeadBodies);
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * RulesClass::MPlayer -- Fetch and process the multiplayer default settings.                  *
 *                                                                                             *
 *    This is used to set the default settings for the multiplayer system.                     *
 *                                                                                             *
 * INPUT:   ini   -- Reference to the INI database.                                            *
 *                                                                                             *
 * OUTPUT:  bool; Was the multiplayer default override section found and processed?            *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/08/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool RulesClass::MPlayer(CCINIClass const & ini)
{
	static char const * const MPLAYER = "MultiplayerDefaults";
	// Yuri's Revenge keeps these defaults in [MultiplayerDialogSettings]; an entry there overrides [MultiplayerDefaults].
	static char const * const MPDIALOG = "MultiplayerDialogSettings";
	if (ini.Is_Present(MPLAYER) || ini.Is_Present(MPDIALOG)) {
		MPMoney = ini.Get_Int(MPLAYER, "Money", MPMoney);
		MPMoney = ini.Get_Int(MPDIALOG, "Money", MPMoney);
		MPMaxMoney = ini.Get_Int(MPLAYER, "MaxMoney", MPMaxMoney);
		MPMaxMoney = ini.Get_Int(MPDIALOG, "MaxMoney", MPMaxMoney);
		MPUnitCount = ini.Get_Int(MPLAYER, "UnitCount", MPUnitCount);
		MPUnitCount = ini.Get_Int(MPDIALOG, "UnitCount", MPUnitCount);
		MPBuildLevel = ini.Get_Int(MPLAYER, "TechLevel", MPBuildLevel);
		MPBuildLevel = ini.Get_Int(MPDIALOG, "TechLevel", MPBuildLevel);
		IsMPBridgeDestruction = ini.Get_Bool(MPLAYER, "BridgeDestruction", IsMPBridgeDestruction);
		IsMPBridgeDestruction = ini.Get_Bool(MPDIALOG, "BridgeDestruction", IsMPBridgeDestruction);
		IsMPShadowGrow = ini.Get_Bool(MPLAYER, "ShadowGrow", IsMPShadowGrow);
		IsMPShadowGrow = ini.Get_Bool(MPDIALOG, "ShadowGrow", IsMPShadowGrow);
		IsMPBasesOn = ini.Get_Bool(MPLAYER, "Bases", IsMPBasesOn);
		IsMPBasesOn = ini.Get_Bool(MPDIALOG, "Bases", IsMPBasesOn);
		IsMPTiberiumGrow = ini.Get_Bool(MPLAYER, "TiberiumGrows", IsMPTiberiumGrow);
		IsMPTiberiumGrow = ini.Get_Bool(MPDIALOG, "TiberiumGrows", IsMPTiberiumGrow);
		IsMPCrates = ini.Get_Bool(MPLAYER, "Crates", IsMPCrates);
		IsMPCrates = ini.Get_Bool(MPDIALOG, "Crates", IsMPCrates);
		IsMPCaptureTheFlag = ini.Get_Bool(MPLAYER, "CaptureTheFlag", IsMPCaptureTheFlag);
		IsMPCaptureTheFlag = ini.Get_Bool(MPDIALOG, "CaptureTheFlag", IsMPCaptureTheFlag);
		IsMPShortGame = ini.Get_Bool(MPLAYER, "ShortGame", IsMPShortGame);
		IsMPShortGame = ini.Get_Bool(MPDIALOG, "ShortGame", IsMPShortGame);
		IsMPBuildOffAlly = ini.Get_Bool(MPLAYER, "BuildOffAlly", IsMPBuildOffAlly);
		IsMPBuildOffAlly = ini.Get_Bool(MPDIALOG, "BuildOffAlly", IsMPBuildOffAlly);
		AlliesAllowed = ini.Get_Bool(MPDIALOG, "AlliesAllowed", AlliesAllowed);
		AllyChangeAllowed = ini.Get_Bool(MPDIALOG, "AllyChangeAllowed", AllyChangeAllowed);
		IsMPFogOfWar = ini.Get_Bool(MPLAYER, "FogOfWar", IsMPFogOfWar);
		IsMPFogOfWar = ini.Get_Bool(MPDIALOG, "FogOfWar", IsMPFogOfWar);
		IsMPMCVRedeploys = ini.Get_Bool(MPLAYER, "MCVRedeploys", IsMPMCVRedeploys);
		IsMPMCVRedeploys = ini.Get_Bool(MPDIALOG, "MCVRedeploys", IsMPMCVRedeploys);
		IsMPMultiEngineer = ini.Get_Bool(MPLAYER, "MultiEngineer", IsMPMultiEngineer);
		IsMPMultiEngineer = ini.Get_Bool(MPDIALOG, "MultiEngineer", IsMPMultiEngineer);
		IsMPSuperWeapons = ini.Get_Bool(MPLAYER, "SuperWeaponsAllowed", IsMPSuperWeapons);
		IsMPSuperWeapons = ini.Get_Bool(MPDIALOG, "SuperWeaponsAllowed", IsMPSuperWeapons);
		MPGameSpeed = ini.Get_Int(MPLAYER, "GameSpeed", MPGameSpeed);
		MPGameSpeed = ini.Get_Int(MPDIALOG, "GameSpeed", MPGameSpeed);
		MPComputerAI = Computer_AI_From_Key(ini.Get_String(MPLAYER, "ComputerAI"), MPComputerAI);
		MPComputerAI = Computer_AI_From_Key(ini.Get_String(MPDIALOG, "ComputerAI"), MPComputerAI);
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * RulesClass::Heap_Maximums -- Fetch and process the heap override values.                    *
 *                                                                                             *
 *    This fetches the maximum heap sizes from the database specified. The heaps will be       *
 *    initialized by this routine as indicated.                                                *
 *                                                                                             *
 * INPUT:   ini   -- Reference to the INI database.                                            *
 *                                                                                             *
 * OUTPUT:  bool; Was the maximum section found and processed?                                 *
 *                                                                                             *
 * WARNINGS:   This process is catastrophic to any data currently existing in the heaps        *
 *             modified. This should only be processed during the game initialization stage.   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/08/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool RulesClass::Heap_Maximums(CCINIClass const & ini)
{
	/*
	**	Heap maximum values.
	*/
	static char const * const MAXIMUMS = "Maximums";
	if (ini.Is_Present(MAXIMUMS)) {
		MaxPlayers = ini.Get_Int(MAXIMUMS, "Players", MaxPlayers);
	}

	return(true);
}


/// <summary>
/// Creates the infantry types declared in the control file.
/// Each entry of the infantry list names a soldier, which is created if the game has not
/// heard of it before. The soldier then reads its own section for its statistics.
/// </summary>
/// <returns>bool; Were any infantry declared?</returns>
bool RulesClass::Do_InfantryTypes(CCINIClass const & ini)
{
	static char const * const INFANTRYTYPES = "InfantryTypes";
	char buffer[32];
	int count = ini.Entry_Count(INFANTRYTYPES);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(INFANTRYTYPES, ini.Get_Entry(INFANTRYTYPES, i), "", buffer, sizeof(buffer))) {
			InfantryTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}


/// <summary>
/// Creates the house types declared in the control file.
/// Each entry of the house list names a house, which is created if the game has not heard
/// of it before. The house then reads its own section for its personality and colors.
/// </summary>
/// <returns>bool; Were any houses declared?</returns>
bool RulesClass::Do_HouseTypes(CCINIClass const & ini)
{
	static char const * const COUNTRIES = "Countries";
	char buffer[32];
	int count = ini.Entry_Count(COUNTRIES);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(COUNTRIES, ini.Get_Entry(COUNTRIES, i), "", buffer, sizeof(buffer))) {
			HouseTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}


/// <summary>
/// Creates the vehicle types declared in the control file.
/// Each entry of the vehicle list names a vehicle, which is created if the game has not
/// heard of it before. The vehicle then reads its own section for its statistics.
/// </summary>
/// <returns>bool; Were any vehicles declared?</returns>
bool RulesClass::Do_VehicleTypes(CCINIClass const & ini)
{
	static char const * const VEHICLETYPES = "VehicleTypes";
	char buffer[32];
	int count = ini.Entry_Count(VEHICLETYPES);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(VEHICLETYPES, ini.Get_Entry(VEHICLETYPES, i), "", buffer, sizeof(buffer))) {
			UnitTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}


/// <summary>
/// Creates the aircraft types declared in the control file.
/// Each entry of the aircraft list names an aircraft, which is created if the game has not
/// heard of it before. The aircraft then reads its own section for its statistics.
/// </summary>
/// <returns>bool; Were any aircraft declared?</returns>
bool RulesClass::Do_AircraftTypes(CCINIClass const & ini)
{
	static char const * const AIRCRAFTTYPES = "AircraftTypes";
	char buffer[32];
	int count = ini.Entry_Count(AIRCRAFTTYPES);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(AIRCRAFTTYPES, ini.Get_Entry(AIRCRAFTTYPES, i), "", buffer, sizeof(buffer))) {
			AircraftTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}


/// <summary>
/// Creates the theaters declared in the control file, in the order they are listed.
/// A theater's position in that list is the number every map, save and sync checksum
/// carries, so a list is read once at startup and never from a map's own rules.
/// </summary>
/// <returns>bool; Were any theaters declared?</returns>
bool RulesClass::Do_Theaters(CCINIClass const & ini)
{
	static char const * const THEATERS = "Theaters";
	char buffer[32];
	int declared = 0;
	int count = ini.Entry_Count(THEATERS);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(THEATERS, ini.Get_Entry(THEATERS, i), "", buffer, sizeof(buffer))) {
			if (TheaterClass::Find_Or_Make(buffer) != NULL) {
				declared++;
			}
		}
	}
	return(declared > 0);
}


/// <summary>
/// Creates the sides declared in the control file and populates them.
/// A side is the umbrella a group of houses fights under -- GDI and Nod being the obvious
/// pair. Each entry names a side and lists the houses that belong to it, and every house
/// named is pointed back at its side so that either can be reached from the other.
/// </summary>
/// <returns>bool; Were any sides declared?</returns>
bool RulesClass::Do_Sides(CCINIClass const & ini)
{
	static char const * const SIDES = "Sides";
	int count = ini.Entry_Count(SIDES);
	DebugString("Processing sides.\n");
	for (int i = 0; i < count; i++) {
		char const * name = ini.Get_Entry(SIDES, i);
		int side = SideClass::From_Name(name);
		SideClass * sidep;
		if (side == SIDE_NONE) {
			sidep = new SideClass(name);
		} else {
			sidep = ::Sides[side];
		}
		sidep->ListPosition = i;
		DebugString("Side %d: %s \n", i, (char const *)sidep->IniName);
		sidep->Houses = ini.Get_House_List(SIDES, name, sidep->Houses);
		for (int house = 0; house < sidep->Houses.Count(); house++) {
			side = sidep->Houses[house];
			HouseTypes[side]->Side = (SideType)::Sides.ID(sidep);
			DebugString("  %s\n", (char const *)HouseTypes[side]->IniName);
		}
	}
	return(count > 0);
}


/// <summary>
/// Creates the super weapon types declared in the control file.
/// Each entry of the super weapon list names a super weapon, which is created if the game
/// has not heard of it before. The weapon then reads its own section for its behavior.
/// </summary>
/// <returns>bool; Were any super weapons declared?</returns>
bool RulesClass::Do_SuperWeaponTypes(CCINIClass const & ini)
{
	static char const * const SUPERWEAPONTYPES = "SuperWeaponTypes";
	char buffer[32];
	int count = ini.Entry_Count(SUPERWEAPONTYPES);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(SUPERWEAPONTYPES, ini.Get_Entry(SUPERWEAPONTYPES, i), "", buffer, sizeof(buffer))) {
			SuperWeaponTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}


/// <summary>
/// Creates the building types declared in the control file.
/// Each entry of the building list names a building, which is created if the game has not
/// heard of it before. The building then reads its own section for its statistics.
/// </summary>
/// <returns>bool; Were any buildings declared?</returns>
bool RulesClass::Do_BuildingTypes(CCINIClass const & ini)
{
	static char const * const BUILDINGTYPES = "BuildingTypes";
	char buffer[32];
	int count = ini.Entry_Count(BUILDINGTYPES);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(BUILDINGTYPES, ini.Get_Entry(BUILDINGTYPES, i), "", buffer, sizeof(buffer))) {
			BuildingTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}


/// <summary>
/// Creates the terrain types declared in the control file.
/// Each entry of the terrain list names a terrain object, which is created if the game has
/// not heard of it before. The object then reads its own section for its behavior.
/// </summary>
/// <returns>bool; Were any terrain objects declared?</returns>
bool RulesClass::Do_TerrainTypes(CCINIClass const & ini)
{
	static char const * const TERRAINTYPES = "TerrainTypes";
	char buffer[32];
	int count = ini.Entry_Count(TERRAINTYPES);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(TERRAINTYPES, ini.Get_Entry(TERRAINTYPES, i), "", buffer, sizeof(buffer))) {
			TerrainTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}


/// <summary>
/// Creates the team types declared in the control file.
/// Unlike the other type readers, each team is filled in as soon as it is created, since a
/// team declaration carries its whole roster and script assignment with it.
/// </summary>
/// <returns>bool; Were any teams declared?</returns>
bool RulesClass::Do_TeamTypes(CCINIClass const & ini)
{
	static char const * const TEAMS = "Teams";
	int count = ini.Entry_Count(TEAMS);
	for (int i = 0; i < count; i++) {
		TeamTypeClass * team = TGet_Class<TeamTypeClass>(ini, TEAMS, ini.Get_Entry(TEAMS, i), NULL);
		team->Read_INI(ini);
	}
	return(count > 0);
}


/// <summary>
/// Creates the smudge types declared in the control file.
/// Each entry of the smudge list names a smudge, which is created if the game has not
/// heard of it before. The smudge then reads its own section for its behavior.
/// </summary>
/// <returns>bool; Were any smudges declared?</returns>
bool RulesClass::Do_SmudgeTypes(CCINIClass const & ini)
{
	static char const * const SMUDGETYPES = "SmudgeTypes";
	char buffer[32];
	int count = ini.Entry_Count(SMUDGETYPES);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(SMUDGETYPES, ini.Get_Entry(SMUDGETYPES, i), "", buffer, sizeof(buffer))) {
			SmudgeTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}


/// <summary>
/// Creates the overlay types declared in the control file.
/// Each entry of the overlay list names an overlay, which is created if the game has not
/// heard of it before. The overlay then reads its own section for its behavior.
/// </summary>
/// <returns>bool; Were any overlays declared?</returns>
bool RulesClass::Do_OverlayTypes(CCINIClass const & ini)
{
	static char const * const OVERLAYTYPES = "OverlayTypes";
	char buffer[32];
	int count = ini.Entry_Count(OVERLAYTYPES);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(OVERLAYTYPES, ini.Get_Entry(OVERLAYTYPES, i), "", buffer, sizeof(buffer))) {
			OverlayTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}


/// <summary>
/// Creates the animation types declared in the control file.
/// Each entry of the animation list names an animation, which is created if the game has
/// not heard of it before. The animation then reads its own section for its behavior.
/// </summary>
/// <returns>bool; Were any animations declared?</returns>
bool RulesClass::Do_AnimTypes(CCINIClass const & ini)
{
	char const * const ANIMATIONS = "Animations";
	char buffer[32];
	int count = ini.Entry_Count(ANIMATIONS);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(ANIMATIONS, ini.Get_Entry(ANIMATIONS, i), "", buffer, sizeof(buffer))) {
			AnimTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}


/// <summary>
/// Creates the voxel animation types declared in the control file.
/// Each entry of the voxel animation list names a type, which is created if the game has
/// not heard of it before. The type then reads its own section for its behavior.
/// </summary>
/// <returns>bool; Were any voxel animations declared?</returns>
bool RulesClass::Do_VoxelAnimTypes(CCINIClass const & ini)
{
	char const * const VOXELANIMS = "VoxelAnims";
	char buffer[32];
	int count = ini.Entry_Count(VOXELANIMS);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(VOXELANIMS, ini.Get_Entry(VOXELANIMS, i), "", buffer, sizeof(buffer))) {
			VoxelAnimTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}


/// <summary>
/// Creates the weapon types declared in the control file.
/// Each entry of the weapon list names a weapon, which is created if the game has not heard
/// of it before. The weapon then reads its own section for its firing behavior.
/// </summary>
/// <remarks>Weapon sections are read in one pass, so a weapon nothing else names reaches
/// that pass only by being declared here. Both [Weapons] and the Ares list [WeaponTypes]
/// declare weapons.</remarks>
/// <returns>bool; Were any weapons declared?</returns>
bool RulesClass::Do_WeaponTypes(CCINIClass const & ini)
{
	static char const * const LISTS[] = {"Weapons", "WeaponTypes"};
	char buffer[32];
	int total = 0;
	for (char const * const list : LISTS) {
		int const count = ini.Entry_Count(list);
		for (int i = 0; i < count; i++) {
			if (ini.Get_String(list, ini.Get_Entry(list, i), "", buffer, sizeof(buffer))) {
				WeaponTypeClass::Find_Or_Make(buffer);
			}
		}
		total += count;
	}
	return(total > 0);
}


/// <summary>
/// Creates the warhead types declared in the control file.
/// Each entry of the warhead list names a warhead, which is created if the game has not
/// heard of it before. The warhead then reads its own section for its damage behavior.
/// </summary>
/// <returns>bool; Were any warheads declared?</returns>
bool RulesClass::Do_WarheadTypes(CCINIClass const & ini)
{
	char buffer[32];
	int count = ini.Entry_Count("Warheads");
	for (int i = 0; i < count; i++) {
		if (ini.Get_String("Warheads", ini.Get_Entry("Warheads", i), "", buffer, sizeof(buffer))) {
			WarheadTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}


/// <summary>
/// Creates the particle types declared in the control file.
/// Each entry of the particle list names a particle, which is created if the game has not
/// heard of it before. The particle then reads its own section for its behavior.
/// </summary>
/// <returns>bool; Were any particles declared?</returns>
bool RulesClass::Do_ParticleTypes(CCINIClass const & ini)
{
	char const * const PARTICLES = "Particles";
	char buffer[32];
	int count = ini.Entry_Count(PARTICLES);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(PARTICLES, ini.Get_Entry(PARTICLES, i), "", buffer, sizeof(buffer))) {
			ParticleTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}


/// <summary>
/// Creates the particle system types declared in the control file.
/// Each entry of the particle system list names a system, which is created if the game has
/// not heard of it before. The system then reads its own section for its behavior.
/// </summary>
/// <returns>bool; Were any particle systems declared?</returns>
bool RulesClass::Do_ParticleSystemTypes(CCINIClass const & ini)
{
	char const * const PARTICLESYSTEMS = "ParticleSystems";
	char buffer[32];
	int count = ini.Entry_Count(PARTICLESYSTEMS);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(PARTICLESYSTEMS, ini.Get_Entry(PARTICLESYSTEMS, i), "", buffer, sizeof(buffer))) {
			ParticleSystemTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}


/// <summary>
/// Creates the tiberium types declared in the control file.
/// Each entry of the tiberium list names a type, which is created if the game has not heard
/// of it before and one of the four slots is free.
/// </summary>
/// <returns>bool; Were any tiberium types declared?</returns>
bool RulesClass::Do_Tiberiums(CCINIClass const & ini)
{
	static char const * const TIBERIUMS = "Tiberiums";
	char buffer[32];
	int count = ini.Entry_Count(TIBERIUMS);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(TIBERIUMS, ini.Get_Entry(TIBERIUMS, i), "", buffer, sizeof(buffer))) {
			TiberiumClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}


/***********************************************************************************************
 * RulesClass::AI -- Processes the AI control constants from the database.                     *
 *                                                                                             *
 *    This will examine the database specified and set the AI override values accordingly.     *
 *                                                                                             *
 * INPUT:   ini   -- Reference to the INI database that holds the AI overrides.                *
 *                                                                                             *
 * OUTPUT:  bool; Was the AI section found and processed?                                      *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/08/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool RulesClass::AI(CCINIClass const & ini)
{
	static char const * const AI = "AI";
	Read_Attack_Plans(ini, AttackPlans);
	if (ini.Is_Present(AI)) {
		AdvancedAIOrders = std::clamp(ini.Get_Int(AI, "AdvancedAIOrders", AdvancedAIOrders), 1, 1000);
		BuildConst = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildConst", BuildConst);
		BuildPower = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildPower", BuildPower);
		BuildRefinery = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildRefinery", BuildRefinery);
		BuildBarracks = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildBarracks", BuildBarracks);
		BuildTech = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildTech", BuildTech);
		BuildWeapons = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildWeapons", BuildWeapons);
		BuildDefense = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildDefense", BuildDefense);
		BuildPDefense = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildPDefense", BuildPDefense);
		NeutralTechBuildings = TGet_TypeList<BuildingTypeClass>(ini, AI, "NeutralTechBuildings", NeutralTechBuildings);
		BuildAA = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildAA", BuildAA);
		AlliedBaseDefenses = TGet_TypeList<BuildingTypeClass>(ini, AI, "AlliedBaseDefenses", AlliedBaseDefenses);
		SovietBaseDefenses = TGet_TypeList<BuildingTypeClass>(ini, AI, "SovietBaseDefenses", SovietBaseDefenses);
		ThirdBaseDefenses = TGet_TypeList<BuildingTypeClass>(ini, AI, "ThirdBaseDefenses", ThirdBaseDefenses);
		std::string fudge = ini.Get_String(AI, "AIForcePredictionFudge");
		if (!fudge.empty()) {
			AIForcePredictionFudge.clear();
			for (std::string const & number : Split_List(fudge, ',', " \t", true)) {
				AIForcePredictionFudge.push_back(atoi(number.c_str()));
			}
			DebugString("[AI] AIForcePredictionFudge read %d numbers; nothing uses them, as in Yuri's Revenge\n", (int)AIForcePredictionFudge.size());
		}
		BuildHelipad = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildHelipad", BuildHelipad);
		BuildRadar = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildRadar", BuildRadar);
		ConcreteWalls = TGet_TypeList<BuildingTypeClass>(ini, AI, "ConcreteWalls", ConcreteWalls);
		NSGates = TGet_TypeList<BuildingTypeClass>(ini, AI, "NSGates", NSGates);
		EWGates = TGet_TypeList<BuildingTypeClass>(ini, AI, "EWGates", EWGates);
		AttackInterval = ini.Get_Float(AI, "AttackInterval", AttackInterval);
		AttackDelay = ini.Get_Float(AI, "AttackDelay", AttackDelay);
		PatrolTime = ini.Get_Float(AI, "PatrolScan", PatrolTime);
		RepairThreshhold = ini.Get_Int(AI, "CreditReserve", RepairThreshhold);
		PathDelay = ini.Get_Float(AI, "PathDelay", PathDelay);
		BlockagePathDelay = ini.Get_Int(AI, "BlockagePathDelay", BlockagePathDelay);
		AutocreateTime = ini.Get_Float(AI, "AutocreateTime", AutocreateTime);
		InfantryReserve = ini.Get_Int(AI, "InfantryReserve", InfantryReserve);
		InfantryBaseMult = ini.Get_Int(AI, "InfantryBaseMult", InfantryBaseMult);
		PowerSurplus = ini.Get_Int(AI, "PowerSurplus", PowerSurplus);
		BaseSizeAdd = ini.Get_Int(AI, "BaseSizeAdd", BaseSizeAdd);
		RefineryRatio = ini.Get_Float(AI, "RefineryRatio", RefineryRatio);
		RefineryLimit = ini.Get_Int(AI, "RefineryLimit", RefineryLimit);
		BarracksRatio = ini.Get_Float(AI, "BarracksRatio", BarracksRatio);
		BarracksLimit = ini.Get_Int(AI, "BarracksLimit", BarracksLimit);
		WarRatio = ini.Get_Float(AI, "WarRatio", WarRatio);
		WarLimit = ini.Get_Int(AI, "WarLimit", WarLimit);
		DefenseRatio = ini.Get_Float(AI, "DefenseRatio", DefenseRatio);
		DefenseLimit = ini.Get_Int(AI, "DefenseLimit", DefenseLimit);
		AARatio = ini.Get_Float(AI, "AARatio", AARatio);
		AALimit = ini.Get_Int(AI, "AALimit", AALimit);
		TeslaRatio = ini.Get_Float(AI, "TeslaRatio", TeslaRatio);
		TeslaLimit = ini.Get_Int(AI, "TeslaLimit", TeslaLimit);
		HelipadRatio = ini.Get_Float(AI, "HelipadRatio", HelipadRatio);
		HelipadLimit = ini.Get_Int(AI, "HelipadLimit", HelipadLimit);
		AirstripRatio = ini.Get_Float(AI, "AirstripRatio", AirstripRatio);
		AirstripLimit = ini.Get_Int(AI, "AirstripLimit", AirstripLimit);
		IsCompEasyBonus = ini.Get_Bool(AI, "CompEasyBonus", IsCompEasyBonus);
		IsComputerParanoid = ini.Get_Bool(AI, "Paranoid", IsComputerParanoid);
		PowerEmergencyFraction = ini.Get_Float(AI, "PowerEmergency", PowerEmergencyFraction);
		AIBaseSpacing = ini.Get_Int(AI, "AIBaseSpacing", AIBaseSpacing);
		AIPlacementSearchFailures = ini.Get_Int(AI, "AIPlacementSearchFailures", AIPlacementSearchFailures);
		GDIWallDefense = ini.Get_Float(AI, "GDIWallDefense", GDIWallDefense);
		GDIWallDefenseCoefficient = ini.Get_Float(AI, "GDIWallDefenseCoefficient", GDIWallDefenseCoefficient);
		NodBaseDefenseCoefficient = ini.Get_Float(AI, "NodBaseDefenseCoefficient", NodBaseDefenseCoefficient);
		GDIBaseDefenseCoefficient = ini.Get_Float(AI, "GDIBaseDefenseCoefficient", GDIBaseDefenseCoefficient);

		// The first two sides inherit the GDI and Nod keys as each file sets them.
		if (Sides.Count() > 0) {
			SideClass * first = Sides[0];
			if (ini.Is_Present(AI, "GDIWallDefense")) first->AIWallDefense = GDIWallDefense;
			if (ini.Is_Present(AI, "GDIWallDefenseCoefficient")) first->AIWallDefenseCoefficient = GDIWallDefenseCoefficient;
			if (ini.Is_Present(AI, "GDIBaseDefenseCoefficient")) first->AIBaseDefenseCoefficient = GDIBaseDefenseCoefficient;
		}
		if (Sides.Count() > 1 && ini.Is_Present(AI, "NodBaseDefenseCoefficient")) {
			Sides[1]->AIBaseDefenseCoefficient = NodBaseDefenseCoefficient;
		}
		MaximumBaseDefenseValue = ini.Get_Int(AI, "MaximumBaseDefenseValue", MaximumBaseDefenseValue);
		ComputerBaseDefenseResponse = ini.Get_Int(AI, "ComputerBaseDefenseResponse", ComputerBaseDefenseResponse);
		AIDetectDisguise = ini.Get_Bool(AI, "AIDetectDisguise", AIDetectDisguise);
		FireSaleKeepThreshold = ini.Get_Int(AI, "FireSaleKeepThreshold", FireSaleKeepThreshold);
		FireSaleStructureWeight = ini.Get_Int(AI, "FireSaleStructureWeight", FireSaleStructureWeight);
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * RulesClass::Powerups -- Process the powerup values from the database.                       *
 *                                                                                             *
 *    This will examine the database and initialize the powerup override values accordingly.   *
 *                                                                                             *
 * INPUT:   ini   -- Reference to the INI database the the powerup values are to be            *
 *                   initialized from.                                                         *
 *                                                                                             *
 * OUTPUT:  bool; Was the powerup section found and processed?                                 *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/08/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool RulesClass::Powerups(CCINIClass const & ini)
{
	static char const * const POWERUPS = "Powerups";
	if (ini.Is_Present(POWERUPS)) {
		for (int crate = CRATE_FIRST; crate < CRATE_COUNT; crate++) {
			char buffer[128];
			if (ini.Get_String(POWERUPS, CrateNames[crate], "0,NONE", buffer, sizeof(buffer))) {

				/*
				**	Share odds.
				*/
				char * token = strtok(buffer, ",");
				if (token) {
					strtrim(token);
					CrateShares[crate] = atoi(token);
				}

				/*
				**	Animation to use.
				*/
				token = strtok(NULL, ",");
				if (token) {
					strtrim(token);
					CrateAnims[crate] = Anim_From_Name(token);
				}

				/*
				**	Whether the powerup may be given on water. Only "yes" and "no" change it.
				*/
				token = strtok(NULL, ",");
				if (token != NULL) {
					strtrim(token);
					if (stricmp(token, "yes") == 0) {
						CrateNaval[crate] = true;
					} else if (stricmp(token, "no") == 0) {
						CrateNaval[crate] = false;
					}
				}

				/*
				**	The argument: a multiplier, damage, money or count, depending on the powerup.
				*/
				token = strtok(NULL, ",");
				if (token != NULL) {
					if (strchr(token, '%') != NULL) {
						CrateData[crate] = Parse_Nearest_Double(token, nullptr) / 100;
					} else {
						strtrim(token);
						CrateData[crate] = Parse_Nearest_Double(token, nullptr);
					}
				}
			}
		}
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * RulesClass::Land_Types -- Inits the land type values.                                       *
 *                                                                                             *
 *    This will set the land movement attributes from the database specified.                  *
 *                                                                                             *
 * INPUT:   ini   -- Reference to the database that has the land value overrides.              *
 *                                                                                             *
 * OUTPUT:  bool; Was the land type sections found and processed?                              *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/08/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool RulesClass::Land_Types(CCINIClass const & ini)
{
	/*
	**	Fetch the movement characteristic data for terrain types.
	*/
	for (int land = LAND_FIRST; land < LAND_COUNT; land++) {
		static char const * _lands[LAND_COUNT] = {
			"Clear",
			"Road",
			"Water",
			"Rock",
			"Wall",
			"Tiberium",
			"Beach",
			"Rough",
			"Ice",
			"Railroad",
			"Tunnel",
			"Weeds",
		};

		static char const * _speeds[SPEED_COUNT] = {
			"Foot",
			"Track",
			"Wheel",
			"Hover",
			"Winged",
			"Float",
			"Amphibious",
			"FloatBeach",
		};

		GroundType * gptr = &Ground[land];

		// In a present land section, Winged is always 1.0 and an absent cost key is 1.0 (RulesClass::Read_LandCharacteristics, 0x674000).
		if (ini.Is_Present(_lands[land])) {
			for (int speed = 0; speed < SPEED_COUNT; speed++) {
				if (speed == SPEED_WINGED) {
					gptr->Cost[speed] = 1.0f;
					continue;
				}
				gptr->Cost[speed] = std::min(ini.Get_Float(_lands[land], _speeds[speed], 1.0), 1.0);
			}
			gptr->Build = ini.Get_Bool(_lands[land], "Buildable", false);
		}
	}
	return(true);
}


/***********************************************************************************************
 * RulesClass::IQ -- Fetches the IQ control values from the INI database.                      *
 *                                                                                             *
 *    This will scan the database specified and retrieve the IQ control values from it. These  *
 *    IQ control values are what gives the IQ rating meaning. It fundimentally controls how    *
 *    the computer behaves.                                                                    *
 *                                                                                             *
 * INPUT:   ini   -- Reference to the INI database to read the IQ controls from.               *
 *                                                                                             *
 * OUTPUT:  bool; Was the IQ section found and processed?                                      *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/11/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool RulesClass::IQ(CCINIClass const & ini)
{
	static char const * const IQCONTROL = "IQ";
	if (ini.Is_Present(IQCONTROL)) {
		MaxIQ = ini.Get_Int(IQCONTROL, "MaxIQLevels", MaxIQ);
		IQSuperWeapons = ini.Get_Int(IQCONTROL, "SuperWeapons", IQSuperWeapons);
		IQProduction = ini.Get_Int(IQCONTROL, "Production", IQProduction);
		IQGuardArea = ini.Get_Int(IQCONTROL, "GuardArea", IQGuardArea);
		IQRepairSell = ini.Get_Int(IQCONTROL, "RepairSell", IQRepairSell);
		IQCrush = ini.Get_Int(IQCONTROL, "AutoCrush", IQCrush);
		IQScatter = ini.Get_Int(IQCONTROL, "Scatter", IQScatter);
		IQContentScan = ini.Get_Int(IQCONTROL, "ContentScan", IQContentScan);
		IQAircraft = ini.Get_Int(IQCONTROL, "Aircraft", IQAircraft);
		IQHarvester = ini.Get_Int(IQCONTROL, "Harvester", IQHarvester);
		IQSellBack = ini.Get_Int(IQCONTROL, "SellBack", IQSellBack);
		return(true);
	}
	return(false);
}


/// <summary>
/// Fetches the flight controls used by jumpjet units.
/// These are the values the jumpjet locomotor consults for its turn rate, speed, cruising
/// height and the lazy wobble it performs while hovering.
/// </summary>
/// <returns>bool; Was a jumpjet control section found in the control file?</returns>
bool RulesClass::Jumpjet_Controls(CCINIClass const & ini)
{
	static char const * const SECTION = "JumpjetControls";
	if (ini.Is_Present(SECTION)) {
		JumpjetTurnRate = ini.Get_Int(SECTION, "TurnRate", JumpjetTurnRate);
		JumpjetSpeed = ini.Get_Int(SECTION, "Speed", JumpjetSpeed);
		JumpjetClimb = ini.Get_Float(SECTION, "Climb", JumpjetClimb);
		JumpjetCruiseHeight = ini.Get_Int(SECTION, "CruiseHeight", JumpjetCruiseHeight);
		JumpjetAcceleration = ini.Get_Float(SECTION, "Acceleration", JumpjetAcceleration);
		JumpjetWobblesPerSecond = ini.Get_Float(SECTION, "WobblesPerSecond", JumpjetWobblesPerSecond);
		JumpjetWobbleDeviation = ini.Get_Int(SECTION, "WobbleDeviation", JumpjetWobbleDeviation);
		JumpjetCloakDetectionRadius = ini.Get_Int(SECTION, "CloakDetectionRadius", JumpjetCloakDetectionRadius);
		PhobosGeneral.JumpjetCrash = ini.Get_Float(SECTION, "Crash", PhobosGeneral.JumpjetCrash);
		PhobosGeneral.IsJumpjetNoWobbles = ini.Get_Bool(SECTION, "NoWobbles", PhobosGeneral.IsJumpjetNoWobbles);
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * RulesClass::Difficulty -- Fetch the various difficulty group settings.                      *
 *                                                                                             *
 *    This routine is used to fetch the various group settings for the difficulty levels.      *
 *                                                                                             *
 * INPUT:   ini   -- Reference to the INI database that has the difficulty setting values.     *
 *                                                                                             *
 * OUTPUT:  bool; Was the difficulty section found and processed.                              *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/10/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool RulesClass::Difficulty(CCINIClass const & ini)
{
	Difficulty_Get(ini, Diff[DIFF_EASY], "Easy");
	Difficulty_Get(ini, Diff[DIFF_NORMAL], "Normal");
	Difficulty_Get(ini, Diff[DIFF_HARD], "Difficult");
	return(true);
}


/***********************************************************************************************
 * Difficulty_Get -- Fetch the difficulty bias values.                                         *
 *                                                                                             *
 *    This will fetch the difficulty bias values for the section specified.                    *
 *                                                                                             *
 * INPUT:   ini   -- Reference the INI database to fetch the values from.                      *
 *                                                                                             *
 *          diff  -- Reference to the difficulty class object to fill in with the values.      *
 *                                                                                             *
 *          section  -- The section identifier to lift the values from.                        *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/11/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
static void Difficulty_Get(CCINIClass const & ini, DifficultyClass & diff, char const * section)
{
	if (ini.Is_Present(section)) {
		diff.FirepowerBias = ini.Get_Float(section, "FirePower", 1);
		diff.GroundspeedBias = ini.Get_Float(section, "Groundspeed", 1);
		diff.AirspeedBias = ini.Get_Float(section, "Airspeed", 1);
		diff.ArmorBias = ini.Get_Float(section, "Armor", 1);
		diff.ROFBias = ini.Get_Float(section, "ROF", 1);
		diff.CostBias = ini.Get_Float(section, "Cost", 1);
		diff.RepairDelay = ini.Get_Float(section, "RepairDelay", .02);
		diff.BuildDelay = ini.Get_Float(section, "BuildDelay", .03);
		diff.IsBuildSlowdown = ini.Get_Bool(section, "BuildSlowdown", false);
		diff.BuildSpeedBias = ini.Get_Float(section, "BuildTime", 1);
		diff.IsWallDestroyer = ini.Get_Bool(section, "DestroyWalls", true);
		diff.IsContentScan = ini.Get_Bool(section, "ContentScan", false);
	}
}


/// <summary>
/// Registers any movies declared in the control file.
/// Movies named in the control file that the game does not already recognize are added to
/// the global movie list, so that a mission can call for a movie the executable was never
/// built to know about.
/// </summary>
/// <returns>bool; Was a movie section found in the control file?</returns>
bool RulesClass::Do_Movies(CCINIClass const & ini)
{
	static char const * const MOVIES = "Movies";
	char buffer[32];
	if (ini.Is_Present(MOVIES)) {
		int count = ini.Entry_Count(MOVIES);
		for (int i = 0; i < count; i++) {
			if (ini.Get_String(MOVIES, ini.Get_Entry(MOVIES, i), "<none>", buffer, sizeof(buffer))) {
				if (VQ_From_Name(buffer) == -1) {
					::Movies.Add(strdup(buffer));
				}
			}
		}
		return(true);
	}
	return(false);
}


/// <summary>
/// Writes the rule data out to a save game stream.
/// </summary>
void RulesClass::Save(SaveStreamClass & stream)
{
	Serialize(stream);
}


/// <summary>
/// Reads the values a save leaves out from the rules files and the map again, as the start of the game did. No save says
/// which powerups a crate may give on water or holds KeepMoviesPlaying= and EffectsOverBuildings=, and one older than revision 191 holds no TiberiumSpreadFix= and no lists of
/// the Phobos script lines.
/// </summary>
void RulesClass::Read_Left_Out_Of_Saves(void)
{
	auto const read = [this](CCINIClass const & ini) {
		Powerups(ini);
		IsTiberiumSpreadFix = ini.Get_Bool("General", "TiberiumSpreadFix", IsTiberiumSpreadFix);
		if (ini.Is_Present("AudioVisual", "KeepMoviesPlaying")) {
			KeepMoviesPlayingForce = Force_Choice(ini.Get_String("AudioVisual", "KeepMoviesPlaying", ""));
		}
		if (ini.Is_Present("AudioVisual", "EffectsOverBuildings")) {
			EffectsOverBuildingsForce = Force_Choice(ini.Get_String("AudioVisual", "EffectsOverBuildings", ""));
		}
		Team_Script_Lists(ini);
	};
	bool const expansion = Addon_Enabled(ADDON_FIRESTORM);
	if (RuleINI != NULL) {
		read(*RuleINI);
	}
	if (expansion) {
		read(FSRuleINI);
	}
	if (Session.Type != GAME_NORMAL) {
		read(MPRuleINI);
		if (expansion) {
			read(FSMPRuleINI);
		}
	}
	if (Scen->SourceFile.Size() > 0) {
		BufferStraw straw(Scen->SourceFile.Data(), Scen->SourceFile.Size());
		CCINIClass map;
		map.Load(straw, false, false, Scen->ScenarioName);
		read(map);
	}
}


/// <summary>
/// Reads the rule data back from a save game stream.
/// </summary>
/// <remarks>Be sure the object heaps have been loaded before calling this routine, since
/// the pointer swizzle needs them.</remarks>
void RulesClass::Load(SaveStreamClass & stream)
{
	stream.Set_Context("RulesClass");
	// A revision 189 save holds neither of these sounds, so the ones read with the rules before the load stay in place.
	VocType const siren = BaseUnderAttackSound;
	VocType const click = GUIBuildSound;
	// The few members a save leaves out must not keep the last game's values.
	Reset();
	BaseUnderAttackSound = siren;
	GUIBuildSound = click;
	Read_Left_Out_Of_Saves();
	Serialize(stream);
}


/// <summary>
/// Checksums the rules, the land types, the mission controls and the crates. Two machines that read the same files
/// for the same map and mode get the same number. A type counts by the order the values name it in.
/// </summary>
std::uint32_t RulesClass::Match_Checksum(void)
{
	std::vector<unsigned char> content;
	Swizzler.Begin_Save();
	SaveStreamClass stream(content, SaveStreamClass::MODE_SAVE);
	stream.Set_Shared(true);
	Serialize(stream);
	stream.Serialize(::Ground);
	stream.Serialize(MissionControl);
	stream.Serialize(CrateShares);
	stream.Serialize(CrateAnims);
	stream.Serialize(CrateData);
	stream.Serialize(CrateNaval);
	return(static_cast<std::uint32_t>(CRC::Memory(content.data(), static_cast<int>(content.size()))));
}


/// <summary>
/// Lists the members the rules hold.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void RulesClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(AmmoCrateDamage);
	stream.Serialize(OverlayExplodeThreshold);
	stream.Serialize(OccupyDamageMultiplier);
	stream.Serialize(OpenToppedDamageMultiplier);
	stream.Serialize(BerserkROFMultiplier);
	stream.Serialize(CrushSpeed);
	stream.Serialize(OpenToppedRangeBonus);
	stream.Serialize(OpenTransportRangeBonus);
	stream.Serialize(OpenTransportDamageMultiplier);
	stream.Serialize(IsAutoDeathAllowLimboed);
	stream.Serialize(IsAutoDeathTechnosDontExistAllowLimboed);
	stream.Serialize(IsAutoDeathTechnosExistAllowLimboed);
	stream.Serialize(IsShrapnelAffectsGround);
	stream.Serialize(IsShrapnelAffectsBuildings);
	stream.Serialize(BunkerDamageMultiplier);
	stream.Serialize(BunkerROFMultiplier);
	stream.Serialize(BunkerWeaponRangeBonus);
	stream.Serialize_Local(BunkerWallsUpSound);
	stream.Serialize_Local(BunkerWallsDownSound);
	stream.Serialize_Local(EnterBioReactorSound);
	stream.Serialize_Local(LeaveBioReactorSound);
	stream.Serialize(OpenToppedWarpDistance);
	stream.Serialize(EMPAIRecoverMission);
	stream.Serialize(IvanWarhead);
	stream.Serialize(IvanDamage);
	stream.Serialize(IvanTimedDelay);
	stream.Serialize(IsCanDetonateTimeBomb);
	stream.Serialize(IsCanDetonateDeathBomb);
	stream.Serialize(IsAutoRepel);
	stream.Serialize(IsPlayerAutoRepel);
	stream.Serialize(IsChronoInfantryCrush);
	stream.Serialize(IsCloningFacilityIgnoresFactories);
	stream.Serialize(DeathWeapon);
	stream.Serialize(IvanIconFlickerRate);
	stream.Serialize_Local(BombTickingSound);
	stream.Serialize_Local(BombAttachSound);
	stream.Serialize(OccupyROFMultiplier);
	stream.Serialize(OccupyWeaponRange);
	stream.Serialize(IronCurtainDuration);
	stream.Serialize(IronCurtainInvokeAnim);
	stream.Serialize(NukeTakeOff);
	stream.Serialize(ChronoPlacement);
	stream.Serialize(ChronoBlast);
	stream.Serialize(ChronoBlastDest);
	stream.Serialize(WarpIn);
	stream.Serialize(WarpOut);
	stream.Serialize(WarpAway);
	stream.Serialize(ChronoSparkle1);
	stream.Serialize_Local(ChronoInSound);
	stream.Serialize_Local(ChronoOutSound);
	stream.Serialize_Local(LetsDoTheTimeWarpOutAgain);
	stream.Serialize_Local(LetsDoTheTimeWarpInAgain);
	stream.Serialize(AIAutoDeployFrameDelay);
	stream.Serialize(AllyParaDropInf);
	stream.Serialize(AllyParaDropNum);
	stream.Serialize(SovParaDropInf);
	stream.Serialize(SovParaDropNum);
	stream.Serialize(YuriParaDropInf);
	stream.Serialize(YuriParaDropNum);
	stream.Serialize(AmerParaDropInf);
	stream.Serialize(AmerParaDropNum);
	stream.Serialize(ParadropRadius);
	stream.Serialize(ParadropInUsableArea);
	stream.Serialize_Local(SpyPlaneCamera);
	stream.Serialize(SpyPlaneCameraFrames);
	stream.Serialize(LightningStormDuration);
	stream.Serialize(LightningStormDeferment);
	stream.Serialize(LightningStormDamage);
	stream.Serialize(LightningWarhead);
	stream.Serialize(LightningHitDelay);
	stream.Serialize(LightningScatterDelay);
	stream.Serialize(LightningCellSpread);
	stream.Serialize(LightningRodRange);
	stream.Serialize(LightningSeparation);
	stream.Serialize(LightningPrintText);
	stream.Serialize(WeatherConClouds);
	stream.Serialize(WeatherConBolts);
	stream.Serialize(DamageFireTypes);
	stream.Serialize(WeatherConBoltExplosion);
	stream.Serialize_Local(LightningSounds);
	stream.Serialize_Local(StormSound);
	stream.Serialize(PsychicRevealRadius);
	stream.Serialize_Local(PsychicRevealActivateSound);
	stream.Serialize_Local(GeneticMutatorActivateSound);
	stream.Serialize_Local(PsychicDominatorActivateSound);
	stream.Serialize(MutateExplosion);
	stream.Serialize(MutateWarhead);
	stream.Serialize(MutateExplosionWarhead);
	stream.Serialize(AnimToInfantry);
	stream.Serialize(ForceShieldRadius);
	stream.Serialize(ForceShieldDuration);
	stream.Serialize(ForceShieldBlackoutDuration);
	stream.Serialize(ForceShieldPlayFadeSoundTime);
	stream.Serialize(ForceShieldInvokeAnim);
	stream.Serialize(DominatorFirstAnim);
	stream.Serialize(DominatorSecondAnim);
	stream.Serialize(DominatorFireAtPercentage);
	stream.Serialize(DominatorDamage);
	stream.Serialize(DominatorWarhead);
	stream.Serialize(DominatorCaptureRange);
	stream.Serialize(PermaControlledAnimationType);
	stream.Serialize(ControlledAnimationType);
	stream.Serialize_Local(YuriMindControlSound);
	stream.Serialize_Local(CreateUnitSound);
	stream.Serialize_Local(CreateInfantrySound);
	stream.Serialize_Local(CreateAircraftSound);
	stream.Serialize_Local(ImpactLandSound);
	stream.Serialize_Local(ImpactWaterSound);
	stream.Serialize_Local(BuildingDamageSound);
	stream.Serialize_Local(DiskLaserChargeUp);
	stream.Serialize_Local(AirstrikeAttackVoice);
	stream.Serialize_Local(AirstrikeAbortSound);
	stream.Serialize_Local(SlavesFreeSound);
	stream.Serialize(SlaveMinerSlaveScan);
	stream.Serialize(SlaveMinerShortScan);
	stream.Serialize(SlaveMinerLongScan);
	stream.Serialize(SlaveMinerScanCorrection);
	stream.Serialize(SlaveMinerKickFrameDelay);
	stream.Serialize_Local(CrateMoneySound);
	stream.Serialize_Local(CrateRevealSound);
	stream.Serialize_Local(CrateFireSound);
	stream.Serialize_Local(CrateArmourSound);
	stream.Serialize_Local(CrateSpeedSound);
	stream.Serialize_Local(CrateUnitSound);
	stream.Serialize_Local(CratePromoteSound);
	stream.Serialize(RadColor);
	stream.Serialize(RadDurationMultiple);
	stream.Serialize(RadApplicationDelay);
	stream.Serialize(RadLevelMax);
	stream.Serialize(ElevationIncrement);
	stream.Serialize(ElevationIncrementBonus);
	stream.Serialize(ElevationBonusCap);
	stream.Serialize(RadLevelDelay);
	stream.Serialize(RadLightDelay);
	stream.Serialize(RadLevelFactor);
	stream.Serialize(RadLightFactor);
	stream.Serialize(RadTintFactor);
	stream.Serialize(RadSiteWarhead);
	stream.Serialize(ChronoBeamColor);
	stream.Serialize(LineTrailColorOverride);
	stream.Serialize(ColorAdd);
	stream.Serialize(LaserTargetColor);
	stream.Serialize_Local(MindClearedSound);
	stream.Serialize(IsRemoveMindControlSilent);
	stream.Serialize(DisplayIncome);
	stream.Serialize(DisplayIncomeDelay);
	stream.Serialize(IsDisplayIncomeAllowAI);
	stream.Serialize(DrainMoneyDisplay);
	stream.Serialize(IsDrainMoneyDisplayOnTarget);
	stream.Serialize(IsDrainMoneyDisplayOnTargetUseDisplayIncome);
	stream.Serialize(IsMindControlPermanentReplaceSilent);
	stream.Serialize(IsRadialIndicatorVisibilitySet);
	stream.Serialize(RadialIndicatorVisibility);
	stream.Serialize_Local(MasterMindOverloadDeathSound);
	stream.Serialize(MindControlAttackLineFrames);
	stream.Serialize(OverloadCount);
	stream.Serialize(OverloadDamage);
	stream.Serialize(OverloadFrames);
	stream.Serialize(AIMinorSuperReadyPercent);
	stream.Serialize(AISuperDefenseProbability);
	stream.Serialize(AISuperDefenseFrames);
	stream.Serialize(AISuperDefenseDistance);
	stream.Serialize(AICaptureNormal);
	stream.Serialize(AICaptureWounded);
	stream.Serialize(AICaptureLowPower);
	stream.Serialize(AICaptureLowMoney);
	stream.Serialize(AICaptureLowMoneyMark);
	stream.Serialize(AICaptureWoundedMark);
	stream.Serialize(LargeVisceroid);
	stream.Serialize(SmallVisceroid);
	stream.Serialize(UnloadingHarvester);
	stream.Serialize(AttackingAircraftSightRange);
	stream.Serialize(TunnelSpeed);
	stream.Serialize(TiberiumHeal);
	stream.Serialize(HSBuilding);
	stream.Serialize(BountyEnablers);
	stream.Serialize(DisplayCreditsDelay);
	stream.Serialize(IsBountyDisplay);
	stream.Serialize(IsSuperBarAllowByDefault);
	stream.Serialize(IsSuperBarKeys);
	stream.Serialize(IsSuperBarToggleKey);
	stream.Serialize(IsPowerDeltaForced);
	stream.Serialize(IsHarvesterCounterForced);
	stream.Serialize(SupportPowersTabForce);
	stream.Serialize(CameoLabelPlatesForce);
	stream.Serialize(AirstrikeRechargeCueForce);
	stream.Serialize(BlockedPlacementCrossForce);
	stream.Serialize(IsEnemyInsignia);
	stream.Serialize(IsKeepAliveSet);
	stream.Serialize(IsFreeMCV);
	stream.Serialize(IsBerzerkAllowed);
	stream.Serialize(PoseDir);
	stream.Serialize(DeployDir);
	stream.Serialize(DropPodPuff);
	stream.Serialize(WaypointAnimationSpeed);
	stream.Serialize(BarrelExplode);
	stream.Serialize(BarrelDebris);
	stream.Serialize(BarrelParticle);
	stream.Serialize(RadarEventColorSpeed);
	stream.Serialize(RadarEventMinRadius);
	stream.Serialize(RadarEventSpeed);
	stream.Serialize(RadarEventRotationSpeed);
	stream.Serialize(FlashFrameTime);
	stream.Serialize(RadarCombatFlashTime);
	stream.Serialize(MaxWaypointPathLength);
	stream.Serialize(Wake);
	stream.Serialize(OreTwinkle);
	stream.Serialize(WeaponNullifyAnim);
	stream.Serialize(OreTwinkleChance);
	stream.Serialize(FlamingInfantry);
	stream.Serialize(AITriggerSuccessWeightDelta);
	stream.Serialize(AITriggerFailureWeightDelta);
	stream.Serialize(AITriggerTrackRecordCoefficient);
	stream.Serialize(VeinholeMonsterStrength);
	stream.Serialize(MaxVeinholeGrowth);
	stream.Serialize(VeinholeGrowthRate);
	stream.Serialize(VeinholeShrinkRate);
	stream.Serialize(VeinAttack);
	stream.Serialize(VeinDamage);
	stream.Serialize(MaximumQueuedObjects);
	stream.Serialize(AircraftFogReveal);
	stream.Serialize(WoodCrateImg);
	stream.Serialize(CrateImg);
	stream.Serialize(WaterCrateImg);
	stream.Serialize(DropPod);
	stream.Serialize(DeadBodies);
	stream.Serialize(MetallicDebris);
	stream.Serialize(BridgeExplosions);
	stream.Serialize_Local(DigSound);
	stream.Serialize(Dig);
	stream.Serialize(IonBlast);
	stream.Serialize(IonBeam);
	stream.Serialize(InfantryExplode);
	stream.Serialize(InfantryHeadPop);
	stream.Serialize(InfantryNuked);
	stream.Serialize(InfantryVirus);
	stream.Serialize(InfantryMutate);
	stream.Serialize(InfantryBrute);
	stream.Serialize(InfantryElectrocuted);
	stream.Serialize(AtmosphereEntry);
	stream.Serialize(PrerequisitePower);
	stream.Serialize(PrerequisiteFactory);
	stream.Serialize(PrerequisiteBarracks);
	stream.Serialize(PrerequisiteRadar);
	stream.Serialize(PrerequisiteTech);
	stream.Serialize(PrerequisiteProc);
	stream.Serialize(PrerequisiteProcAlternate);
	stream.Serialize_Local(GateUpSound);
	stream.Serialize_Local(SpySatActivationSound);
	stream.Serialize_Local(SpySatDeactivationSound);
	stream.Serialize_Local(EnterGrinderSound);
	stream.Serialize_Local(GateDownSound);
	stream.Serialize(JumpjetTurnRate);
	stream.Serialize(JumpjetSpeed);
	stream.Serialize(JumpjetClimb);
	stream.Serialize(JumpjetCruiseHeight);
	stream.Serialize(JumpjetAcceleration);
	stream.Serialize(JumpjetWobblesPerSecond);
	stream.Serialize(JumpjetWobbleDeviation);
	stream.Serialize(RadarEventSuppressionDistances);
	stream.Serialize(RadarEventVisibilityDurations);
	stream.Serialize(RadarEventDurations);
	stream.Serialize(IonCannonDamage);
	stream.Serialize(RailgunDamageRadius);
	stream.Serialize(ZoomInFactor);
	stream.Serialize(ConditionRedSparkingProbability);
	stream.Serialize(ConditionYellowSparkingProbability);
	stream.Serialize(TiberiumExplosionDamage);
	stream.Serialize(TiberiumStrength);
	stream.Serialize(MinLowPowerProductionSpeed);
	stream.Serialize(MaxLowPowerProductionSpeed);
	stream.Serialize(LowPowerPenaltyModifier);
	stream.Serialize(MultipleFactory);
	stream.Serialize(MultipleFactoryCap);
	stream.Serialize(MaximumCheerRate);
	stream.Serialize(IsAttackCursorOnDisguise);
	stream.Serialize(CraterLevel);
	stream.Serialize(TreeFlammability);
	stream.Serialize(MissileSpeedVar);
	stream.Serialize(MissileROTVar);
	stream.Serialize(MissileSafetyAltitude);
	stream.Serialize(ApproachTargetResetMultiplier);
	stream.Serialize(DropPodWeapon);
	stream.Serialize(IsDropPodTrailerSet);
	stream.Serialize(DropPodTrailer);
	stream.Serialize(DropPodHeight);
	stream.Serialize(DropPodSpeed);
	stream.Serialize(DropPodAngle);
	stream.Serialize(ScrollMultiplier);
	stream.Serialize(DirectRockingCoefficient);
	stream.Serialize(FallBackCoefficient);
	stream.Serialize(VoxelSpecularStrength);
	stream.Serialize(VoxelShadeScale);
	stream.Serialize(VoxelSpecularFromView);
	stream.Serialize(CrewEscape);
	stream.Serialize(ThreatPerOccupant);
	stream.Serialize(ShakeScreen);
	stream.Serialize(HoverHeight);
	stream.Serialize(HoverBob);
	stream.Serialize(HoverBoost);
	stream.Serialize(HoverAcceleration);
	stream.Serialize(HoverBrake);
	stream.Serialize(HoverDampen);
	stream.Serialize(PlacementDelay);
	stream.Serialize(ExplosiveVoxelDebris);
	stream.Serialize(TireVoxelDebris);
	stream.Serialize(ScrapVoxelDebris);
	stream.Serialize(BridgeVoxelMax);
	stream.Serialize(CloakingStages);
	stream.Serialize(RevealTriggerRadius);
	stream.Serialize(IceCrackingWeight);
	stream.Serialize(IceBreakingWeight);
	stream.Serialize(ShipSinkingWeight);
	stream.Serialize(IsAlliedWallTransparency);
	stream.Serialize(IsMissileLaunchHoldsMove);
	stream.Serialize(IsAlliedSolidTransparency);
	stream.Serialize(ParachuteMaxFallRate);
	stream.Serialize(NoParachuteMaxFallRate);
	stream.Serialize_Local(IceCrackSounds);
	stream.Serialize(CliffBackImpassability);
	stream.Serialize(VeteranRatio);
	stream.Serialize(VeteranCombat);
	stream.Serialize(VeteranCritChance);
	stream.Serialize(VeteranSpeed);
	stream.Serialize(VeteranSight);
	stream.Serialize(VeteranArmor);
	stream.Serialize(VeteranROF);
	stream.Serialize(VeteranCap);
	stream.Serialize_Local(CloakSound);
	stream.Serialize_Local(DecloakSound);
	stream.Serialize(IsDecloakSoundSet);
	stream.Serialize_Local(SellSound);
	stream.Serialize_Local(GameClosed);
	stream.Serialize_Local(IncomingMessage);
	stream.Serialize_Local(SystemError);
	stream.Serialize_Local(OptionsChanged);
	stream.Serialize_Local(GameForming);
	stream.Serialize_Local(PlayerLeft);
	stream.Serialize_Local(PlayerJoined);
	stream.Serialize_Local(Construction);
	stream.Serialize_Local(CreditTicks);
	stream.Serialize_Local(BuildingDieSound);
	stream.Serialize_Local(BuildingSlam);
	stream.Serialize_Local(RadarOn);
	stream.Serialize_Local(RadarOff);
	stream.Serialize_Local(ScoldSound);
	stream.Serialize_Local(GUIMainButtonSound);
	// A revision 189 save holds no siren; Load keeps the one in force.
	if (stream.Revision() >= 190) {
		stream.Serialize_Local(BaseUnderAttackSound);
	}
	stream.Serialize_Local(GUITabSound);
	// A revision 189 save holds no click; Load keeps the one in force.
	if (stream.Revision() >= 190) {
		stream.Serialize_Local(GUIBuildSound);
	}
	stream.Serialize_Local(TeslaCharge);
	stream.Serialize_Local(TeslaZap);
	stream.Serialize_Local(GenericClick);
	stream.Serialize_Local(GenericBeep);
	stream.Serialize_Local(StartPlanningModeSound);
	stream.Serialize_Local(EndPlanningModeSound);
	stream.Serialize_Local(PlaceBeaconSound);
	stream.Serialize_Local(AddPlanningModeCommandSound);
	stream.Serialize_Local(BlowupSound);
	stream.Serialize_Local(HealCrateSound);
	stream.Serialize_Local(ChuteSound);
	stream.Serialize_Local(StopSound);
	stream.Serialize_Local(GuardSound);
	stream.Serialize_Local(UpgradeVeteranSound);
	stream.Serialize_Local(UpgradeEliteSound);
	stream.Serialize(EliteFlashTimer);
	stream.Serialize(VeteranFlashTimer);
	stream.Serialize(IsIronCurtainFlash);
	stream.Serialize(DetailMinFrameRateNormal);
	stream.Serialize(DetailBufferZoneWidth);
	stream.Serialize_Local(BuildingGarrisonedSound);
	stream.Serialize_Local(BuildingAbandonedSound);
	stream.Serialize_Local(BuildingRepairedSound);
	stream.Serialize_Local(ScatterSound);
	stream.Serialize_Local(DeploySound);
	stream.Serialize_Local(CheerSound);
	stream.Serialize_Local(LightningSound);
	stream.Serialize_Local(SinkingSound);
	stream.Serialize_Local(RepairBridgeSound);
	stream.Serialize_Local(VoiceIFVRepair);
	stream.Serialize(WorstLowPowerBuildRateCoefficient);
	stream.Serialize(BestLowPowerBuildRateCoefficient);
	stream.Serialize(WallBuildSpeedCoefficient);
	stream.Serialize(ChargeToDrainRatio);
	stream.Serialize(DamageToFirestormDamageCoefficient);
	stream.Serialize(TrackedUphill);
	stream.Serialize(TrackedDownhill);
	stream.Serialize(WheeledUphill);
	stream.Serialize(WheeledDownhill);
	stream.Serialize(SpotlightMovementRadius);
	stream.Serialize(SpotlightLocationRadius);
	stream.Serialize(SpotlightSpeed);
	stream.Serialize(SpotlightAcceleration);
	stream.Serialize(SpotlightAngle);
	stream.Serialize(SpotlightRadius);
	stream.Serialize(WindDirection);
	stream.Serialize(CameraRange);
	stream.Serialize(FlightLevel);
	stream.Serialize_Local(BuildingDrop);
	stream.Serialize(Scorches);
	stream.Serialize(Scorches1);
	stream.Serialize(Scorches2);
	stream.Serialize(Scorches3);
	stream.Serialize(Scorches4);
	stream.Serialize(Craters);
	stream.Serialize(RepairBay);
	stream.Serialize(GDIGateOne);
	stream.Serialize(GDIGateTwo);
	stream.Serialize(NodGateOne);
	stream.Serialize(NodGateTwo);
	stream.Serialize(WallTower);
	stream.Serialize(GDIPowerPlant);
	stream.Serialize(GDIPowerTurbine);
	stream.Serialize(NodRegularPower);
	stream.Serialize(NodAdvancedPower);
	stream.Serialize(ThirdPowerPlant);
	stream.Serialize(GDIFirestormGenerator);
	stream.Serialize(GDIHunterSeeker);
	stream.Serialize(NodHunterSeeker);
	stream.Serialize(BuildConst);
	stream.Serialize(BuildPower);
	stream.Serialize(BuildRefinery);
	stream.Serialize(Shipyard);
	stream.Serialize(BuildBarracks);
	stream.Serialize(BuildTech);
	stream.Serialize(BuildWeapons);
	stream.Serialize(BuildDefense);
	stream.Serialize(BuildPDefense);
	stream.Serialize(BuildAA);
	stream.Serialize(AlliedBaseDefenses);
	stream.Serialize(SovietBaseDefenses);
	stream.Serialize(ThirdBaseDefenses);
	stream.Serialize(TunnelTypes);
	stream.Serialize(AIForcePredictionFudge);
	stream.Serialize(AISafeDistance);
	stream.Serialize(AIFriendlyDistance);
	stream.Serialize(PurifierBonus);
	stream.Serialize(AIVirtualPurifiers);
	stream.Serialize(SpyPowerBlackout);
	stream.Serialize(SpyMoneyStealPercent);
	stream.Serialize(SelfHealInfantryFrames);
	stream.Serialize(SelfHealInfantryAmount);
	stream.Serialize(SelfHealUnitFrames);
	stream.Serialize(SelfHealUnitAmount);
	stream.Serialize(BuildHelipad);
	stream.Serialize(BuildRadar);
	stream.Serialize(ConcreteWalls);
	stream.Serialize(NSGates);
	stream.Serialize(EWGates);
	stream.Serialize(GDIWallDefense);
	stream.Serialize(GDIWallDefenseCoefficient);
	stream.Serialize(NodBaseDefenseCoefficient);
	stream.Serialize(GDIBaseDefenseCoefficient);
	stream.Serialize(ComputerBaseDefenseResponse);
	stream.Serialize(AIDetectDisguise);
	stream.Serialize(FireSaleKeepThreshold);
	stream.Serialize(FireSaleStructureWeight);
	stream.Serialize(MaximumBaseDefenseValue);
	stream.Serialize(BaseUnit);
	stream.Serialize(HarvesterUnit);
	stream.Serialize(PadAircraft);
	stream.Serialize(SecretInfantry);
	stream.Serialize(SecretUnits);
	stream.Serialize(SecretBuildings);
	// A revision 189 save holds no list, and the types here are an earlier game's, so the list is emptied. Only the random
	// map generator reads it, for a new game whose rules are read again.
	if (stream.Revision() >= 190) {
		stream.Serialize(NeutralTechBuildings);
	} else {
		NeutralTechBuildings.Clear();
	}
	stream.Serialize(OnFire);
	stream.Serialize(TreeFire);
	stream.Serialize(Smoke1);
	stream.Serialize(Smoke2);
	stream.Serialize(FirestormActiveAnim);
	stream.Serialize(FirestormIdleAnim);
	stream.Serialize(FirestormAirAnim);
	stream.Serialize(FirestormGroundAnim);
	stream.Serialize(MoveFlash);
	stream.Serialize(Behind);
	stream.Serialize(BombParachute);
	stream.Serialize(Parachute);
	stream.Serialize(GuardAreaTargetingDelay);
	stream.Serialize(NormalTargetingDelay);
	stream.Serialize(PrismType);
	stream.Serialize(PrismSupportModifier);
	stream.Serialize(PrismSupportMax);
	stream.Serialize(PrismSupportDelay);
	stream.Serialize(PrismSupportDuration);
	stream.Serialize(PrismSupportScale);
	stream.Serialize(SplashList);
	stream.Serialize(DefaultMirageDisguises);
	stream.Serialize(InfantryBlinkDisguiseTime);
	stream.Serialize(DisabledDisguiseDetectionPercent);
	stream.Serialize(SmallFire);
	stream.Serialize(LargeFire);
	stream.Serialize(IsAnimationFires);
	stream.Serialize(IsRing1Glow);
	stream.Serialize(Paratrooper);
	stream.Serialize(Disguise);
	stream.Serialize(AlliedDisguise);
	stream.Serialize(SovietDisguise);
	stream.Serialize(ThirdDisguise);
	stream.Serialize(Technician);
	stream.Serialize(Engineer);
	stream.Serialize(Pilot);
	stream.Serialize(AlliedCrew);
	stream.Serialize(SovietCrew);
	stream.Serialize(ThirdCrew);
	stream.Serialize(FlameDamage);
	stream.Serialize(FlameDamage2);
	stream.Serialize(NukeWarhead);
	stream.Serialize(NukeProjectile);
	stream.Serialize(NukeDown);
	stream.Serialize(EMPulseWarhead);
	stream.Serialize(EMPulseProjectile);
	stream.Serialize(C4Warhead);
	stream.Serialize(CrushWarhead);
	stream.Serialize(FallingDamageMultiplier);
	stream.Serialize(CurrentStrengthDamage);
	stream.Serialize(DrainMoneyFrameDelay);
	stream.Serialize(DrainMoneyAmount);
	stream.Serialize(DrainAnimationType);
	stream.Serialize(V3Warhead);
	stream.Serialize(V3EliteWarhead);
	stream.Serialize(DMislWarhead);
	stream.Serialize(DMislEliteWarhead);
	stream.Serialize(CMislWarhead);
	stream.Serialize(CMislEliteWarhead);
	stream.Serialize(V3Rocket);
	stream.Serialize(DMisl);
	stream.Serialize(CMisl);
	stream.Serialize(IonCannonWarhead);
	stream.Serialize(FirestormWarhead);
	stream.Serialize(VeinholeWarhead);
	stream.Serialize(IonStormWarhead);
	stream.Serialize(VeinholeTypeClass);
	stream.Serialize(DefaultLargeGreySmokeSystem);
	stream.Serialize(DefaultSmallGreySmokeSystem);
	stream.Serialize(DefaultSparkSystem);
	stream.Serialize(DefaultLargeRedSmokeSystem);
	stream.Serialize(DefaultSmallRedSmokeSystem);
	stream.Serialize(DefaultDebrisSmokeSystem);
	stream.Serialize(DefaultFireStreamSystem);
	stream.Serialize(DefaultFirestormExplosionSystem);
	stream.Serialize(DefaultTestParticleSystem);
	stream.Serialize(DefaultRepairParticleSystem);
	stream.Serialize(MyEffectivenessCoefficientDefault);
	stream.Serialize(TargetEffectivenessCoefficientDefault);
	stream.Serialize(TargetSpecialThreatCoefficientDefault);
	stream.Serialize(TargetStrengthCoefficientDefault);
	stream.Serialize(TargetDistanceCoefficientDefault);
	stream.Serialize(DumbMyEffectivenessCoefficient);
	stream.Serialize(DumbTargetEffectivenessCoefficient);
	stream.Serialize(DumbTargetSpecialThreatCoefficient);
	stream.Serialize(DumbTargetStrengthCoefficient);
	stream.Serialize(DumbTargetDistanceCoefficient);
	stream.Serialize(EnemyHouseThreatBonus);
	stream.Serialize(HunterSeekerDetonateProximity);
	stream.Serialize(HunterSeekerDescendProximity);
	stream.Serialize(HunterSeekerDescentSpeed);
	stream.Serialize(HunterSeekerAscentSpeed);
	stream.Serialize(HunterSeekerEmergeSpeed);
	stream.Serialize(TurboBoost);
	stream.Serialize(AttackInterval);
	stream.Serialize(AttackDelay);
	stream.Serialize(PowerEmergencyFraction);
	stream.Serialize(AirstripRatio);
	stream.Serialize(AirstripLimit);
	stream.Serialize(HelipadRatio);
	stream.Serialize(HelipadLimit);
	stream.Serialize(TeslaRatio);
	stream.Serialize(TeslaLimit);
	stream.Serialize(AARatio);
	stream.Serialize(AALimit);
	stream.Serialize(DefenseRatio);
	stream.Serialize(DefenseLimit);
	stream.Serialize(WarRatio);
	stream.Serialize(WarLimit);
	stream.Serialize(BarracksRatio);
	stream.Serialize(BarracksLimit);
	stream.Serialize(RefineryLimit);
	stream.Serialize(RefineryRatio);
	stream.Serialize(BaseSizeAdd);
	stream.Serialize(PowerSurplus);
	stream.Serialize(InfantryReserve);
	stream.Serialize(InfantryBaseMult);
	stream.Serialize(SoloCrateMoney);
	stream.Serialize(CrateMoneyBonus);
	stream.Serialize(IsArmorCrateStacking);
	stream.Serialize(IsFirepowerCrateStacking);
	stream.Serialize(TreeStrength);
	stream.Serialize(UnitCrateType);
	stream.Serialize(PatrolTime);
	stream.Serialize(TeamDelays);
	stream.Serialize(AlliedBaseDefenseCounts);
	stream.Serialize(SovietBaseDefenseCounts);
	stream.Serialize(ThirdBaseDefenseCounts);
	stream.Serialize(AIExtraRefineries);
	stream.Serialize(AISlaveMinerNumber);
	stream.Serialize(AIRestrictReplaceTime);
	stream.Serialize(MaximumBuildingPlacementFailures);
	stream.Serialize(AIPickWallDefensePercent);
	stream.Serialize(HarvestersPerRefinery);
	stream.Serialize(AIHateDelays);
	stream.Serialize(DissolveUnfilledTeamDelay);
	stream.Serialize(AIIonCannonConYardValue);
	stream.Serialize(AIIonCannonWarFactoryValue);
	stream.Serialize(AIIonCannonPowerValue);
	stream.Serialize(AIIonCannonEngineerValue);
	stream.Serialize(AIIonCannonThiefValue);
	stream.Serialize(AIIonCannonHarvesterValue);
	stream.Serialize(AIIonCannonMCVValue);
	stream.Serialize(AIIonCannonAPCValue);
	stream.Serialize(AIIonCannonBaseDefenseValue);
	stream.Serialize(AIIonCannonPlugValue);
	stream.Serialize(AIIonCannonHelipadValue);
	stream.Serialize(AIIonCannonTempleValue);
	stream.Serialize(AIIonCannonTechCenterValue);
	stream.Serialize(AIAlternateProductionCreditCutoff);
	// Load has read them from the rules for an earlier save.
	if (stream.Revision() >= COMPUTER_AI_REVISION) {
		stream.Serialize(AITargetTypeLists);
		stream.Serialize(AIScriptLists);
	}
	stream.Serialize(MultiplayerAICreditMultipliers);
	stream.Serialize(MinimumAIDefensiveTeams);
	stream.Serialize(MaximumAIDefensiveTeams);
	stream.Serialize(TotalAITeamCap);
	stream.Serialize(AIUseTurbineUpgradeChance);
	stream.Serialize(FillEarliestTeamProbability);
	stream.Serialize(CloakDelay);
	stream.Serialize(GameSpeedBias);
	stream.Serialize(NervousBias);
	stream.Serialize(ExplosionSpread);
	stream.Serialize(SupressRadius);
	stream.Serialize(MaxIQ);
	stream.Serialize(IQSuperWeapons);
	stream.Serialize(IQProduction);
	stream.Serialize(IQGuardArea);
	stream.Serialize(IQRepairSell);
	stream.Serialize(IQCrush);
	stream.Serialize(IQScatter);
	stream.Serialize(IQContentScan);
	stream.Serialize(IQAircraft);
	stream.Serialize(IQHarvester);
	stream.Serialize(IQSellBack);
	stream.Serialize(AIBaseSpacing);
	stream.Serialize(AIPlacementSearchFailures);
	stream.Serialize(AINavalYardAdjacency);
	stream.Serialize(SilverCrate);
	stream.Serialize(WoodCrate);
	stream.Serialize(WaterCrate);
	stream.Serialize(CrateMinimum);
	stream.Serialize(CrateMaximum);
	stream.Serialize(LZScanRadius);
	stream.Serialize(FlareAnim);
	stream.Serialize(MPMoney);
	stream.Serialize(MPMaxMoney);
	stream.Serialize(MPUnitCount);
	stream.Serialize(MPBuildLevel);
	stream.Serialize(DropZoneRadius);
	stream.Serialize(MessageDelay);
	stream.Serialize(MessageSilosNeeded);
	stream.Serialize(SavourDelay);
	stream.Serialize(MaxPlayers);
	stream.Serialize(BaseDefenseDelay);
	stream.Serialize(SuspendPriority);
	stream.Serialize(SuspendDelay);
	stream.Serialize(AlliedSurvivorDivisor);
	stream.Serialize(SovietSurvivorDivisor);
	stream.Serialize(ThirdSurvivorDivisor);
	stream.Serialize(ReloadRate);
	stream.Serialize(AutocreateTime);
	stream.Serialize(BuildupTime);
	stream.Serialize(HarvesterLoadRate);
	stream.Serialize(HarvesterDumpRate);
	stream.Serialize(IsHarvesterScanAfterUnload);
	stream.Serialize(IsDecloakDamagedTargets);
	stream.Serialize(IsAmphibiousUnload);
	stream.Serialize(IsNoQueueUpToUnload);
	stream.Serialize(IsExtendedAircraftMissions);
	stream.Serialize(ExtendedAircraftMissionsUnlandDamage);
	stream.Serialize(IsNoQueueUpToEnter);
	stream.Serialize(NoQueueUpToEnterBoardDistance);
	stream.Serialize(IsAmphibiousEnter);
	stream.Serialize(IsAttackMoveAggressive);
	stream.Serialize(IsAttackMoveUpdateTarget);
	stream.Serialize(IsAttackMoveIgnoreWeaponCheck);
	stream.Serialize(IsApproachTargetStopWhenInRange);
	stream.Serialize(AIAttackMoveTargetingDelay);
	stream.Serialize(PlayerAttackMoveTargetingDelay);
	stream.Serialize(IsCombatAlert);
	stream.Serialize(CombatAlertDefault);
	stream.Serialize(IsCombatAlertIgnoreBuilding);
	stream.Serialize(IsCombatAlertSuppressIfInScreen);
	stream.Serialize(CombatAlertInterval);
	stream.Serialize(IsCombatAlertSuppressIfAllyDamage);
	stream.Serialize(IsCombatAlertMakeAVoice);
	stream.Serialize(IsCombatAlertUseFeedbackVoice);
	stream.Serialize(IsCombatAlertUseAttackVoice);
	stream.Serialize(IsCombatAlertUseEVA);
	stream.Serialize(IsOpenToppedIgnoreRangefinding);
	stream.Serialize(IsOpenToppedUseTransportRangeModifiers);
	stream.Serialize(IsOpenToppedCheckTransportDisableWeapons);
	stream.Serialize(IsMindControlIgnoreSize);
	stream.Serialize(MindControlLinkVisibleToHouse);
	stream.Serialize(IsMultiMindControlReleaseVictim);
	stream.Serialize(IsBuildingTypeSelectable);
	stream.Serialize(IsAttachEffectReplaceLongerDuration);
	stream.Serialize(IsDiscardOnSequencesImmediate);
	stream.Serialize(IsDiscardOnMoveBasedOnDestination);
	stream.Serialize(IsDiscardOnConsiderHarvestingAsStationary);
	stream.Serialize(IsAttachEffectsAttachOnOwnerChange);
	stream.Serialize(IsForceWeaponInRangeTechnoOnly);
	stream.Serialize(IsForceWeaponInRangeApplyRangeModifiers);
	stream.Serialize(IsForceAAWeaponInRangeApplyRangeModifiers);
	stream.Serialize(IsBuildingProductionQueue);
	stream.Serialize(IsExplodesKillPassengers);
	stream.Serialize(IsShieldApplyArmorMult);
	stream.Serialize(IsProjectileInterceptable);
	stream.Serialize(IsInterceptorGuardRangeCylindrical);
	stream.Serialize(IsInterceptorApplyFirepowerMult);
	stream.Serialize(IsCritApplyChancePerTarget);
	stream.Serialize(IsCritExtraDamageApplyFirepowerMult);
	stream.Serialize(IsSplitsTargetingDistanceCylindrical);
	stream.Serialize(IsSplitsAllowRepeatTargets);
	stream.Serialize(IsSplitsUseWeaponTargeting);
	stream.Serialize(IsAirburstUseCluster);
	stream.Serialize(IsAirburstTargetAsSourceSkipHeight);
	stream.Serialize(IsAirburstWeaponApplyFirepowerMult);
	stream.Serialize(IsCritAnimOnAffectedTargets);
	stream.Serialize(IsCritSuppressWhenIntercepted);
	Serialize_Shield_Types(stream);
	Serialize_Effect_Types(stream);
	Serialize_Laser_Trail_Types(stream);
	stream.Serialize(AtomDamage);
	stream.Serialize(Diff);
	stream.Serialize(QuakeDamagePercent);
	stream.Serialize(QuakeChance);
	stream.Serialize(GrowthRate);
	stream.Serialize(ShroudRate);
	stream.Serialize(FogRate);
	stream.Serialize(IceGrowthRate);
	stream.Serialize(VeinGrowthRate);
	stream.Serialize(IceSolidifyDelay);
	stream.Serialize(AmbientLightChangeRate);
	stream.Serialize(AmbientLightChangeStep);
	stream.Serialize(CrateTime);
	stream.Serialize(TimerWarning);
	stream.Serialize(TiberiumTransmogrify);
	// Load has read it from the rules for an earlier save.
	if (stream.Revision() >= COMPUTER_AI_REVISION) {
		stream.Serialize(IsTiberiumSpreadFix);
	}
	stream.Serialize(IsTiberiumDamageEnabled);
	stream.Serialize(IsTiberiumHealEnabled);
	stream.Serialize(NukeTime);
	stream.Serialize(EMPulseTime);
	stream.Serialize(IonCannonTime);
	stream.Serialize(FirestormTime);
	stream.Serialize(SpeakDelay);
	stream.Serialize(DamageDelay);
	stream.Serialize(StealthSpeakDelay);
	stream.Serialize(SubterraneanSpeakDelay);
	stream.Serialize(IsDegradeEnabled);
	stream.Serialize(DegradePercentage);
	stream.Serialize(DegradeAmountNormal);
	stream.Serialize(DegradeAmountConsumer);
	stream.Serialize(Gravity);
	stream.Serialize(LeptonsPerSightIncrease);
	stream.Serialize(Incoming);
	stream.Serialize(MinDamage);
	stream.Serialize(MaxDamage);
	stream.Serialize(RepairStep);
	stream.Serialize(RepairPercent);
	stream.Serialize(IRepairStep);
	stream.Serialize(URepairStep);
	stream.Serialize(CampaignMoneyDeltaEasy);
	stream.Serialize(CampaignMoneyDeltaHard);
	stream.Serialize(RepairRate);
	stream.Serialize(URepairRate);
	stream.Serialize(IRepairRate);
	stream.Serialize(SelfHealStep);
	stream.Serialize(SelfHealRate);
	stream.Serialize(SelfHealCap);
	stream.Serialize(ConditionGreen);
	stream.Serialize(ConditionYellow);
	stream.Serialize(ConditionRed);
	stream.Serialize(RandomAnimateTime);
	stream.Serialize(CloseEnoughDistance);
	stream.Serialize(StrayDistance);
	stream.Serialize(RelaxedStrayDistance);
	stream.Serialize(GuardModeStrayDistance);
	stream.Serialize(CrushDistance);
	stream.Serialize(CrateRadius);
	stream.Serialize(HomingScatter);
	stream.Serialize(BallisticScatter);
	stream.Serialize(RefundPercent);
	stream.Serialize(BridgeStrength);
	stream.Serialize(BuildSpeedBias);
	stream.Serialize(C4Delay);
	stream.Serialize(RepairThreshhold);
	stream.Serialize(PathDelay);
	stream.Serialize(BlockagePathDelay);
	stream.Serialize(MovieTime);
	stream.Serialize(TiberiumShortScan);
	stream.Serialize(TiberiumLongScan);
	stream.Serialize(HarvesterTooFarDistance);
	stream.Serialize(ChronoHarvTooFarDistance);
	stream.Serialize(ChronoDelay);
	stream.Serialize(ChronoReinfDelay);
	stream.Serialize(ChronoTrigger);
	stream.Serialize(ChronoDistanceFactor);
	stream.Serialize(ChronoMinimumDelay);
	stream.Serialize(ChronoRangeMinimum);
	stream.Serialize(ChronoErasedSuperWeapons);
	stream.Serialize(UndeployScattersInfantry);
	stream.Serialize(IsHouseDoesNotOwnAtMost);
	stream.Serialize(LightningFrequency);
	stream.Serialize(LightningRandomness);
	stream.Serialize(LightningDamage);
	stream.Serialize(LightningDuration);
	stream.Serialize(LightningDeferment);
	stream.Serialize(CollapseChance);
	stream.Serialize(WeedCapacity);
	stream.Serialize(ExtraUnitLight);
	stream.Serialize(ExtraInfantryLight);
	stream.Serialize(ExtraAircraftLight);
	stream.Serialize(IsComputerParanoid);
	stream.Serialize(IsCurleyShuffle);
	stream.Serialize(IsMultiMCV);
	stream.Serialize(IsRecheckPrerequisites);
	stream.Serialize(IsLargeSidebarStrips);
	stream.Serialize(IsUseCameoSortOrder);
	stream.Serialize(IsSortCameoByName);
	stream.Serialize(IsBlendedFog);
	stream.Serialize(IsCompEasyBonus);
	stream.Serialize(IsFineDifficulty);
	stream.Serialize(IsExplosiveHarvester);
	stream.Serialize(TiberiumExplosiveWarhead);
	stream.Serialize(TiberiumExplosiveAnim);
	stream.Serialize(IsHealthBar);
	stream.Serialize(IsAllyReveal);
	stream.Serialize(IsSeparate);
	stream.Serialize(IsTreeTarget);
	stream.Serialize(IsNamed);
	stream.Serialize(IsAutoCrush);
	stream.Serialize(IsSmartDefense);
	stream.Serialize(IsScatter);
	stream.Serialize(IsRevealByHeight);
	stream.Serialize(IsShroudedSubteranneanMovesAllowed);
	stream.Serialize(IsShroudGrow);
	stream.Serialize(IsMPShadowGrow);
	stream.Serialize(IsMPBasesOn);
	stream.Serialize(IsMPTiberiumGrow);
	stream.Serialize(IsMPCrates);
	stream.Serialize(IsMPAIPlayers);
	stream.Serialize(IsMPCaptureTheFlag);
	stream.Serialize(IsMPBridgeDestruction);
	stream.Serialize(IsMPShortGame);
	stream.Serialize(IsMPBuildOffAlly);
	stream.Serialize(IsMPFogOfWar);
	stream.Serialize(IsMPMCVRedeploys);
	stream.Serialize(IsMPMultiEngineer);
	stream.Serialize(IsMPSuperWeapons);
	stream.Serialize(MPGameSpeed);
	if (stream.Revision() >= COMPUTER_AI_REVISION) {
		stream.Serialize(MPComputerAI);
		MPComputerAI = Computer_AI_From_Number(static_cast<int>(MPComputerAI));
	}
	stream.Serialize(AlliesAllowed);
	stream.Serialize(AllyChangeAllowed);
	stream.Serialize(NodAIBuildsWalls);
	stream.Serialize(AIBuildsWalls);
	stream.Serialize(UseMinDefenseRule);
	stream.Serialize(EMPulseSparkles);
	stream.Serialize(WebbedInfantry);
	stream.Serialize(JumpjetCloakDetectionRadius);
	stream.Serialize(DropPodInfantryMinimum);
	stream.Serialize(DropPodInfantryMaximum);
	stream.Serialize(DropPodTypes);
	stream.Serialize(TalkBubbleTime);
	stream.Serialize(PrerequisiteGDIFactory);
	stream.Serialize(PrerequisiteNodFactory);
	stream.Serialize(EngineerCaptureLevel);
	stream.Serialize(EngineerDamage);
	stream.Serialize(IsEngineerAlwaysCaptureTech);
	stream.Serialize(IsRepairStopOnInsufficientFunds);
	stream.Serialize(IsTogglePowerAllowed);
	stream.Serialize(IsUnitsUnsellable);
	stream.Serialize(IsDamageAirConsiderBridges);
	stream.Serialize(IsTypeSelectUseDeploy);
	stream.Serialize(IsEnemyWrench);
	stream.Serialize(GenericPrerequisites);
	stream.Serialize(IsTeamRetaliate);
	stream.Serialize(IsAIAttackModesFire);
	stream.Serialize(IsFirestormTriggerHumans);
	stream.Serialize(IsAirstrikeRechargeAnyTarget);
	stream.Serialize(IsAllowParallelAIQueues);
	stream.Serialize(IsDebugKeysEnabled);
	stream.Serialize(IsBypassBuildLimitSet);
	stream.Serialize(AllowBypassBuildLimit);
	stream.Serialize(MutateFriendly);
	stream.Serialize(IronCurtainColor);
	stream.Serialize(ForceShieldColor);
	stream.Serialize(BerserkColor);
	stream.Serialize(ScriptedCameraHeight);
	stream.Serialize(IsKeepWarheadVerses);
	stream.Serialize(IsKeepWarheadVersesSet);
	stream.Serialize(IsEMEffectPulse);
	stream.Serialize(IsEMEffectPulseSet);
	stream.Serialize(IsMoveToCellWide);
	stream.Serialize(IsMoveToCellWideSet);
	stream.Serialize(IsBodyFrameFromIdle);
	stream.Serialize(AircraftWaypointReload);
	stream.Serialize(WaypointAttackFromFirst);
	stream.Serialize(PathUnrestrictedFallback);
	if (stream.Revision() >= COMPUTER_AI_REVISION) {
		stream.Serialize(AttackPlans);
		stream.Serialize(AdvancedAIOrders);
		stream.Serialize(IsRepairBaseNodes);
		stream.Serialize(IsPromoteIncludeSpawns);
	}
	if (stream.Revision() >= PHOBOS_KEYS_REVISION) {
		stream.Serialize(PhobosKeys);
		stream.Serialize(TerrainKeys);
		stream.Serialize(InterfaceKeys);
		Serialize_Object_Display_Types(stream);
		KeyTable::Serialize(ObjectDisplay, stream);
		KeyTable::Serialize(DrawGeneral, stream);
		KeyTable::Serialize(DrawVisuals, stream);
		TechnoKeys->Serialize(stream);
		stream.Serialize(PhobosGeneral);
		ProjectileDefault.Serialize(stream);
		WeaponDefault.Serialize(stream);
		stream.Serialize(RadiationKinds);
		stream.Serialize(WarheadDefault);
		stream.Serialize(AnimDefault);
		stream.Serialize(UnitDefault);
	}
}


template <typename T>
static void Detach_Pointer(AbstractClass const * target, T *& slot)
{
	if (target == slot) {
		slot = NULL;
	}
}


/// <summary>
/// Removes all references to the specified object from the rules.
/// The rules hold direct pointers to a great many object types and warheads, and keep
/// lists of others. This routine is called as part of the general detach process when an
/// object is about to be destroyed, so that no rule is left pointing at freed memory.
/// </summary>
void RulesClass::Detach(AbstractClass const * target, bool all)
{
	RadiationKinds.Detach(target);
	Detach_Pointer(target, LargeVisceroid);
	Detach_Pointer(target, TiberiumExplosiveWarhead);
	Detach_Pointer(target, TiberiumExplosiveAnim);
	Detach_Pointer(target, SmallVisceroid);
	Detach_Pointer(target, UnloadingHarvester);
	Detach_Pointer(target, VeinAttack);
	Detach_Pointer(target, Wake);
	Detach_Pointer(target, OreTwinkle);
	Detach_Pointer(target, WeaponNullifyAnim);
	Detach_Pointer(target, FlamingInfantry);
	Detach_Pointer(target, DropPodWeapon);
	Detach_Pointer(target, DropPodTrailer);
	Detach_Pointer(target, FlameDamage);
	Detach_Pointer(target, FlameDamage2);
	Detach_Pointer(target, NukeWarhead);
	Detach_Pointer(target, EMPulseWarhead);
	Detach_Pointer(target, C4Warhead);
	Detach_Pointer(target, CrushWarhead);
	Detach_Pointer(target, DrainAnimationType);
	Detach_Pointer(target, V3Warhead);
	Detach_Pointer(target, V3EliteWarhead);
	Detach_Pointer(target, DMislWarhead);
	Detach_Pointer(target, DMislEliteWarhead);
	Detach_Pointer(target, CMislWarhead);
	Detach_Pointer(target, CMislEliteWarhead);
	Detach_Pointer(target, V3Rocket.Type);
	Detach_Pointer(target, DMisl.Type);
	Detach_Pointer(target, CMisl.Type);
	Detach_Pointer(target, IonCannonWarhead);
	Detach_Pointer(target, FirestormWarhead);
	Detach_Pointer(target, EMPulseSparkles);
	Detach_Pointer(target, VeinholeWarhead);
	Detach_Pointer(target, DefaultFirestormExplosionSystem);
	Detach_Pointer(target, DefaultLargeGreySmokeSystem);
	Detach_Pointer(target, DefaultSmallGreySmokeSystem);
	Detach_Pointer(target, DefaultSparkSystem);
	Detach_Pointer(target, DefaultLargeRedSmokeSystem);
	Detach_Pointer(target, DefaultSmallRedSmokeSystem);
	Detach_Pointer(target, DefaultDebrisSmokeSystem);
	Detach_Pointer(target, DefaultFireStreamSystem);
	Detach_Pointer(target, DefaultTestParticleSystem);
	Detach_Pointer(target, DefaultRepairParticleSystem);
	Detach_Pointer(target, VeinholeTypeClass);
	Detach_Pointer(target, Smoke1);
	Detach_Pointer(target, Smoke2);
	Detach_Pointer(target, MoveFlash);
	Detach_Pointer(target, Behind);
	Detach_Pointer(target, BombParachute);
	Detach_Pointer(target, Parachute);
	Detach_Pointer(target, SmallFire);
	Detach_Pointer(target, LargeFire);
	Detach_Pointer(target, FlareAnim);
	Detach_Pointer(target, UnitCrateType);
	Detach_Pointer(target, Paratrooper);
	Detach_Pointer(target, Disguise);
	Detach_Pointer(target, Technician);
	Detach_Pointer(target, Engineer);
	Detach_Pointer(target, Pilot);
	Detach_Pointer(target, AlliedCrew);
	Detach_Pointer(target, SovietCrew);
	Detach_Pointer(target, ThirdCrew);
	RepairBay.Delete((BuildingTypeClass const *)target);
	Detach_Pointer(target, GDIGateOne);
	Detach_Pointer(target, GDIGateTwo);
	Detach_Pointer(target, NodGateOne);
	Detach_Pointer(target, NodGateTwo);
	Detach_Pointer(target, WallTower);
	Detach_Pointer(target, GDIPowerPlant);
	Detach_Pointer(target, GDIPowerTurbine);
	Detach_Pointer(target, NodRegularPower);
	Detach_Pointer(target, NodAdvancedPower);
	Detach_Pointer(target, ThirdPowerPlant);
	Detach_Pointer(target, GDIFirestormGenerator);
	Detach_Pointer(target, GDIHunterSeeker);
	Detach_Pointer(target, NodHunterSeeker);
	Detach_Pointer(target, NukeProjectile);
	Detach_Pointer(target, NukeDown);
	Detach_Pointer(target, EMPulseProjectile);
	Detach_Pointer(target, TireVoxelDebris);
	Detach_Pointer(target, ScrapVoxelDebris);
	Detach_Pointer(target, AtmosphereEntry);
	Detach_Pointer(target, InfantryExplode);
	Detach_Pointer(target, InfantryHeadPop);
	Detach_Pointer(target, InfantryNuked);
	Detach_Pointer(target, InfantryVirus);
	Detach_Pointer(target, InfantryMutate);
	Detach_Pointer(target, InfantryBrute);
	Detach_Pointer(target, InfantryElectrocuted);
	Detach_Pointer(target, IonBlast);
	Detach_Pointer(target, IronCurtainInvokeAnim);
	Detach_Pointer(target, NukeTakeOff);
	Detach_Pointer(target, ChronoPlacement);
	Detach_Pointer(target, ChronoBlast);
	Detach_Pointer(target, ChronoBlastDest);
	Detach_Pointer(target, WarpIn);
	Detach_Pointer(target, WarpOut);
	Detach_Pointer(target, WarpAway);
	Detach_Pointer(target, ChronoSparkle1);
	Detach_Pointer(target, LightningWarhead);
	Detach_Pointer(target, WeatherConBoltExplosion);
	Detach_Pointer(target, MutateWarhead);
	Detach_Pointer(target, MutateExplosionWarhead);
	Detach_Pointer(target, ForceShieldInvokeAnim);
	Detach_Pointer(target, DominatorFirstAnim);
	Detach_Pointer(target, DominatorSecondAnim);
	Detach_Pointer(target, DominatorWarhead);
	Detach_Pointer(target, PermaControlledAnimationType);
	Detach_Pointer(target, ControlledAnimationType);
	Detach_Pointer(target, IonBeam);
	Detach_Pointer(target, Dig);
	Detach_Pointer(target, FirestormIdleAnim);
	Detach_Pointer(target, FirestormAirAnim);
	Detach_Pointer(target, FirestormActiveAnim);
	Detach_Pointer(target, FirestormGroundAnim);
	Detach_Pointer(target, BarrelExplode);
	Detach_Pointer(target, BarrelParticle);
	Detach_Pointer(target, DropPodPuff);
	Detach_Pointer(target, IonStormWarhead);
	Detach_Pointer(target, WebbedInfantry);

	BarrelDebris.Delete((VoxelAnimTypeClass const *)target);

	OnFire.Delete((AnimTypeClass const *)target);

	TreeFire.Delete((AnimTypeClass const *)target);

	SplashList.Delete((AnimTypeClass const *)target);

	Scorches.Delete((SmudgeTypeClass const *)target);
	Scorches1.Delete((SmudgeTypeClass const *)target);
	Scorches2.Delete((SmudgeTypeClass const *)target);
	Scorches3.Delete((SmudgeTypeClass const *)target);
	Scorches4.Delete((SmudgeTypeClass const *)target);

	Craters.Delete((SmudgeTypeClass const *)target);

	HarvesterUnit.Delete((UnitTypeClass const *)target);
	PrerequisiteProcAlternate.Delete((UnitTypeClass const *)target);
	for (GenericPrerequisiteClass & group : GenericPrerequisites) {
		group.Alternates.Delete((TechnoTypeClass const *)target);
	}
	BaseUnit.Delete((UnitTypeClass const *)target);

	BuildConst.Delete((BuildingTypeClass const *)target);
	BuildPower.Delete((BuildingTypeClass const *)target);
	BuildRefinery.Delete((BuildingTypeClass const *)target);
	Shipyard.Delete((BuildingTypeClass const *)target);
	BuildBarracks.Delete((BuildingTypeClass const *)target);
	BuildTech.Delete((BuildingTypeClass const *)target);
	BuildWeapons.Delete((BuildingTypeClass const *)target);
	BuildDefense.Delete((BuildingTypeClass const *)target);
	BuildPDefense.Delete((BuildingTypeClass const *)target);
	BuildAA.Delete((BuildingTypeClass const *)target);
	AlliedBaseDefenses.Delete((BuildingTypeClass const *)target);
	SovietBaseDefenses.Delete((BuildingTypeClass const *)target);
	ThirdBaseDefenses.Delete((BuildingTypeClass const *)target);
	BuildHelipad.Delete((BuildingTypeClass const *)target);
	BuildRadar.Delete((BuildingTypeClass const *)target);

	ConcreteWalls.Delete((BuildingTypeClass const *)target);

	NSGates.Delete((BuildingTypeClass const *)target);
	EWGates.Delete((BuildingTypeClass const *)target);

	PadAircraft.Delete((AircraftTypeClass const *)target);

	SecretInfantry.Delete((InfantryTypeClass const *)target);
	SecretUnits.Delete((UnitTypeClass const *)target);
	SecretBuildings.Delete((BuildingTypeClass const *)target);

	DeadBodies.Delete((AnimTypeClass const *)target);

	DropPod.Delete((AnimTypeClass const *)target);

	MetallicDebris.Delete((AnimTypeClass const *)target);

	BridgeExplosions.Delete((AnimTypeClass const *)target);

	HSBuilding.Delete((BuildingTypeClass const *)target);
}


/***********************************************************************************************
 * RulesClass::Objects -- Fetch all the object characteristic values.                          *
 *                                                                                             *
 *    This will parse the specified INI database and fetch all the object characteristic       *
 *    values specified therein.                                                                *
 *                                                                                             *
 * INPUT:   ini   -- Reference to the ini database to scan.                                    *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/10/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool RulesClass::Objects(CCINIClass const & ini)
{
	/*
	**	A NukeMaker warhead fetches its payload by name, so make sure that weapon is read.
	*/
	WeaponTypeClass::Find_Or_Make("NukePayload");

	/*
	**	Fetch the house attribute override values.
	*/
	for (int house = HOUSE_FIRST; house < HouseTypes.Count(); house++) {
		HouseTypes[house]->Read_INI(ini);
	}

	// Every country has named its side by now, so the sides read their own sections last.
	for (int side = 0; side < Sides.Count(); side++) {
		Sides[side]->Read_INI(ini);
	}

	// Structures name their tunnel network when they read, so the networks come first.
	TunnelNetworks::Read(ini, TunnelTypes);

	/*
	**	Fetch the game object values from the rules file.
	*/
	for (int index = 0; index < SuperWeaponTypes.Count(); index++) {
		SuperWeaponTypes[index]->Read_INI(ini);
	}
	TypeMarks.SuperWeapons = SuperWeaponTypes.Count();

	for (int anim = 0; anim < AnimTypes.Count(); anim++) {
		AnimTypes[anim]->Read_INI(ArtINI);
	}
	TypeMarks.Anims = AnimTypes.Count();

	int bindex;
	for (bindex = 0; bindex < BuildingTypes.Count(); bindex++) {
		BuildingTypes[bindex]->Read_INI(ini);
	}
	TypeMarks.Buildings = BuildingTypes.Count();

	for (int aindex = 0; aindex < AircraftTypes.Count(); aindex++) {
		AircraftTypes[aindex]->Read_INI(ini);
	}
	TypeMarks.Aircraft = AircraftTypes.Count();

	for (int uindex = 0; uindex < UnitTypes.Count(); uindex++) {
		UnitTypes[uindex]->Read_INI(ini);
	}
	TypeMarks.Units = UnitTypes.Count();

	for (int iindex = 0; iindex < InfantryTypes.Count(); iindex++) {
		stricmp(InfantryTypes[iindex]->IniName, "MUTANT"); /// the result of this comparison is discarded
		InfantryTypes[iindex]->Read_INI(ini);
	}
	TypeMarks.Infantry = InfantryTypes.Count();

	// The weapons are read before the projectiles, as in gamemd, so a weapon that a projectile's AirburstWeapon or
	// ShrapnelWeapon creates is read only because ReadLateTypes, by default, reads the lists again until neither grows.
	int windex = 0;
	int proj = 0;
	do {
		for (; windex < Weapons.Count(); windex++) {
			Weapons[windex]->Read_INI(ini);
		}
		for (; proj < BulletTypes.Count(); proj++) {
			BulletTypes[proj]->Read_INI(ini);
		}
	} while (IsReadLateTypes && (windex < Weapons.Count() || proj < BulletTypes.Count()));
	TypeMarks.Weapons = windex;
	TypeMarks.Bullets = proj;

	for (int whead = 0; whead < ::Warheads.Count(); whead++) {
		::Warheads[whead]->Read_INI(ini);
	}
	TypeMarks.Warheads = ::Warheads.Count();

	for (int tindex = 0; tindex < TerrainTypes.Count(); tindex++) {
		TerrainTypes[tindex]->Read_INI(ini);
	}
	TypeMarks.Terrains = TerrainTypes.Count();

	for (int sindex = 0; sindex < SmudgeTypes.Count(); sindex++) {
		SmudgeTypes[sindex]->Read_INI(ini);
	}
	TypeMarks.Smudges = SmudgeTypes.Count();

	for (int oindex = 0; oindex < OverlayTypes.Count(); oindex++) {
		OverlayTypes[oindex]->Read_INI(ini);
	}
	TypeMarks.Overlays = OverlayTypes.Count();

	for (int pindex = 0; pindex < ParticleTypes.Count(); pindex++) {
		ParticleTypes[pindex]->Read_INI(ini);
	}
	TypeMarks.Particles = ParticleTypes.Count();

	for (int psindex = 0; psindex < ParticleSystemTypes.Count(); psindex++) {
		ParticleSystemTypes[psindex]->Read_INI(ini);
	}
	TypeMarks.ParticleSystems = ParticleSystemTypes.Count();

	for (int vindex = 0; vindex < VoxelAnimTypes.Count(); vindex++) {
		VoxelAnimTypes[vindex]->Read_INI(ini);
	}
	TypeMarks.VoxelAnims = VoxelAnimTypes.Count();

	for (int tibindex = 0; tibindex < Tiberiums.Count(); tibindex++) {
		if (Tiberium_Is_Changed(ini, Tiberiums[tibindex])) {
			Tiberiums[tibindex]->Read_INI(ini);
		}
	}
	TypeMarks.Tiberiums = Tiberiums.Count();

	/*
	**	Fetch the mission control values.
	*/
	for (int mission = MISSION_FIRST; mission < MISSION_COUNT; mission++) {
		MissionControlClass * miss = &MissionControl[mission];
		miss->Mission = (MissionType)mission;
		miss->Read_INI(ini);
	}
	return(true);
}


/// <summary>
/// Fetches the identifying checksum of the main rule file.
/// This routine is used when comparing rule versions between machines, so that a
/// multiplayer game can be refused when the players are not running the same rules. The
/// Firestorm rule file is folded into the result whenever that addon is enabled, and each
/// multiplayer rule file whenever it supplied a section. An absent file has to leave the
/// result alone, because an empty database still hashes to a value of its own. The random map
/// settings of RMGMD.INI are folded in too, because two machines with different settings lay out
/// different maps from the same seed.
/// </summary>
/// <returns>Returns with the unique ID of the rules currently in force.</returns>
int RulesClass::Get_Rule_Unique_ID(void)
{
	int id = RuleINI->Get_Unique_ID();
	if (Addon_Enabled(ADDON_FIRESTORM)) {
		id += FSRuleINI.Get_Unique_ID();
	}
	if (MPRuleINI.Section_Count() > 0) {
		id += MPRuleINI.Get_Unique_ID();
	}
	if (Addon_Enabled(ADDON_FIRESTORM) && FSMPRuleINI.Section_Count() > 0) {
		id += FSMPRuleINI.Get_Unique_ID();
	}
	id += Load_RMG_Settings().Unique_ID();
	return(id);
}


/// <summary>
/// Fetches the identifying checksum of the art control file.
/// This routine serves the same purpose as its rule and AI counterparts -- it lets the
/// game tell whether two machines are working from the same art data. The Firestorm art
/// file is folded into the result whenever that addon is enabled.
/// </summary>
/// <returns>Returns with the unique ID of the art rules currently in force.</returns>
int RulesClass::Get_Art_Unique_ID(void)
{
	int id = ArtINI.Get_Unique_ID();
	if (Addon_Enabled(ADDON_FIRESTORM) == true) {
		CCFileClass artfs(DeploymentConfig.ArtExpansionFile.c_str());
		if (artfs.Is_Available() == true) {
			CCINIClass artfsini;
			artfsini.Load(artfs, false);
			id += artfsini.Get_Unique_ID();
		}
	}
	return(id);
}


/// <summary>
/// Fetches the identifying checksum of the AI control file.
/// This routine is used when comparing rule versions between machines, so that a
/// multiplayer game can be refused when the players are not running the same AI rules.
/// The Firestorm AI file is folded into the result whenever that addon is enabled.
/// </summary>
/// <returns>Returns with the unique ID of the AI rules currently in force.</returns>
int RulesClass::Get_AI_Unique_ID(void)
{
	int id = AIINI.Get_Unique_ID();
	if (Addon_Enabled(ADDON_FIRESTORM)) {
		id += FSAIINI.Get_Unique_ID();
	}
	return(id);
}


/// <summary>
/// Loads the art control file into the art database.
/// This routine throws away whatever art rules were previously loaded and reads ART.INI
/// afresh. The initialization pass calls it before any object type is created, since the
/// type objects take their imagery from this database.
/// </summary>
void RulesClass::Load_Art_INI(void)
{
	ArtINI.Clear();
	CCFileClass art(DeploymentConfig.ArtFile.c_str());
	ArtINI.Load(art, false);
}


/// <summary>
/// Reads one missile type's flight settings from the keys named "<prefix>PauseFrames" and so on
/// (RulesClass::General, 0x66D530), keeping the current value of any key that is absent.
/// </summary>
void RulesClass::RocketTypeStruct::Read(CCINIClass const & ini, char const * section, char const * prefix)
{
	auto key = [prefix](char const * name) {
		return(std::string(prefix) + name);
	};
	PauseFrames = ini.Get_Int(section, key("PauseFrames").c_str(), PauseFrames);
	TiltFrames = ini.Get_Int(section, key("TiltFrames").c_str(), TiltFrames);
	PitchInitial = (float)ini.Get_Float(section, key("PitchInitial").c_str(), PitchInitial);
	PitchFinal = (float)ini.Get_Float(section, key("PitchFinal").c_str(), PitchFinal);
	TurnRate = (float)ini.Get_Float(section, key("TurnRate").c_str(), TurnRate);
	RaiseRate = ini.Get_Int(section, key("RaiseRate").c_str(), RaiseRate);
	Acceleration = (float)ini.Get_Float(section, key("Acceleration").c_str(), Acceleration);
	Altitude = ini.Get_Int(section, key("Altitude").c_str(), Altitude);
	Damage = ini.Get_Int(section, key("Damage").c_str(), Damage);
	EliteDamage = ini.Get_Int(section, key("EliteDamage").c_str(), EliteDamage);
	BodyLength = ini.Get_Int(section, key("BodyLength").c_str(), BodyLength);
	IsLazyCurve = ini.Get_Bool(section, key("LazyCurve").c_str(), IsLazyCurve);
	Type = TGet_Class(ini, section, key("Type").c_str(), Type);
}


void RulesClass::RocketTypeStruct::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(PauseFrames);
	stream.Serialize(TiltFrames);
	stream.Serialize(PitchInitial);
	stream.Serialize(PitchFinal);
	stream.Serialize(TurnRate);
	stream.Serialize(RaiseRate);
	stream.Serialize(Acceleration);
	stream.Serialize(Altitude);
	stream.Serialize(Damage);
	stream.Serialize(EliteDamage);
	stream.Serialize(BodyLength);
	stream.Serialize(IsLazyCurve);
	stream.Serialize(Type);
}


RulesClass::RocketTypeStruct const * RulesClass::Rocket_Of(AircraftTypeClass const * type) const
{
	if (type == NULL) {
		return(NULL);
	}
	if (type->IsMissileCustom) {
		return(&type->MissileFlight);
	}
	if (type == V3Rocket.Type) {
		return(&V3Rocket);
	}
	if (type == CMisl.Type) {
		return(&CMisl);
	}
	if (type == DMisl.Type) {
		return(&DMisl);
	}
	return(NULL);
}


WarheadTypeClass const * RulesClass::Rocket_Warhead(AircraftTypeClass const * type, bool elite) const
{
	if (type->IsMissileCustom) {
		return(elite ? type->MissileEliteWarhead : type->MissileWarhead);
	}
	if (type == V3Rocket.Type) {
		return(elite ? V3EliteWarhead : V3Warhead);
	}
	if (type == CMisl.Type) {
		return(elite ? CMislEliteWarhead : CMislWarhead);
	}
	return(elite ? DMislEliteWarhead : DMislWarhead);
}
