/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#include "always.h"

#include "phobosgeneral.h"

#include "_rules.h"

#include "_voxel.h"
#include "builtype.h"
#include "ccini.h"
#include "classids.h"
#include "dbgprint.h"
#include "mission.h"
#include "nametable.h"
#include "rules.h"
#include "savestream.h"
#include "scheme.h"
#include "strutil.h"

#include <algorithm>
#include <cstdio>
#include <iterator>


PhobosGeneralKeys::TeamDelayKind Team_Delay_Kind_From_Name(char const * text, PhobosGeneralKeys::TeamDelayKind fallback)
{
	static constexpr NameEntry Names[] = {
		{"startingpoint", PhobosGeneralKeys::TEAM_DELAY_STARTING_POINT},
		{"playercount", PhobosGeneralKeys::TEAM_DELAY_PLAYER_COUNT},
		{"allies", PhobosGeneralKeys::TEAM_DELAY_ALLIES},
		{"ally", PhobosGeneralKeys::TEAM_DELAY_ALLIES},
		{"enemies", PhobosGeneralKeys::TEAM_DELAY_ENEMIES},
		{"enemy", PhobosGeneralKeys::TEAM_DELAY_ENEMIES},
		{"alivecount", PhobosGeneralKeys::TEAM_DELAY_ALIVE_COUNT},
		{"aliveallies", PhobosGeneralKeys::TEAM_DELAY_ALIVE_ALLIES},
		{"alliveally", PhobosGeneralKeys::TEAM_DELAY_ALIVE_ALLIES},
		{"aliveenemies", PhobosGeneralKeys::TEAM_DELAY_ALIVE_ENEMIES},
		{"aliveenemy", PhobosGeneralKeys::TEAM_DELAY_ALIVE_ENEMIES},
		{"none", PhobosGeneralKeys::TEAM_DELAY_NONE},
	};
	int const kind = Enum_From_Name(Names, text, -1);
	if (kind < 0 && text[0] != '\0') {
		DebugString("Rules: TeamDelays.DynamicType=%s is not a known kind\n", text);
	}
	return(kind >= 0 ? (PhobosGeneralKeys::TeamDelayKind)kind : fallback);
}


int PhobosGeneralKeys::Team_Delay(int players, int difficulty) const
{
	if (players < 1 || players > TEAM_DELAY_COUNTS || difficulty < 0 || difficulty >= (int)std::size(TeamDelays[0].Frames)) {
		return(0);
	}
	return(std::max(TeamDelays[players - 1].Frames[difficulty], 0));
}


int Sparkle_Places_From_Names(char const * text, int fallback)
{
	static NameEntry const Names[] = {
		{"none", PhobosGeneralKeys::SPARKLE_NONE},
		{"building", PhobosGeneralKeys::SPARKLE_BUILDING},
		{"occupants", PhobosGeneralKeys::SPARKLE_OCCUPANTS},
		{"occupantslots", PhobosGeneralKeys::SPARKLE_OCCUPANT_SLOTS},
		{"all", PhobosGeneralKeys::SPARKLE_ALL},
	};
	std::vector<std::string> const words = Split_List(text, ',', " \t", true);
	if (words.empty()) {
		return(fallback);
	}
	int places = 0;
	for (std::string const & word : words) {
		int const place = Enum_From_Name(Names, word.c_str(), -1);
		if (place < 0) {
			DebugString("Rules: %s is no place for ChronoSparkleBuildingDisplayPositions\n", word.c_str());
			return(fallback);
		}
		places |= place;
	}
	return(places);
}


ClassID Locomotor_By_Name(CCINIClass const & ini, char const * section, ClassID const & fallback)
{
	static constexpr struct {char const * Name; ClassID const * Identifier;} NAMES[] = {
		{"Drive", &ClassID_DriveLocomotion}, {"Hover", &ClassID_HoverLocomotion}, {"Tunnel", &ClassID_TunnelLocomotion},
		{"Walk", &ClassID_WalkLocomotion}, {"DropPod", &ClassID_BallisticLocomotion}, {"Fly", &ClassID_FlyerLocomotion},
		{"Teleport", &ClassID_TeleportLocomotion}, {"Mech", &ClassID_MechLocomotion}, {"Ship", &ClassID_ShipLocomotion},
		{"Jumpjet", &ClassID_JumpjetLocomotion}, {"Rocket", &ClassID_RocketLocomotion}};

	std::string const text = ini.Get_String(section, "Locomotor");
	for (auto const & name : NAMES) {
		if (stricmp(name.Name, text.c_str()) == 0) {
			return(*name.Identifier);
		}
	}
	return(fallback);
}


/// <summary>
/// Notes whether an INI makes the rules Phobos rules. PhobosRules in [General] decides over the lists of types.
/// </summary>
void PhobosGeneralKeys::Read_Kind(CCINIClass const & ini)
{
	static char const * const LISTS[] = {"AttachEffectTypes", "BannerTypes", "DigitalDisplayTypes", "InsigniaTypes", "LaserTrailTypes", "RadiationTypes",
		"SelectBoxTypes", "ShieldTypes"};
	HasPhobosLists = HasPhobosLists || std::ranges::any_of(LISTS, [&](char const * list) {return(ini.Entry_Count(list) > 0);});
	if (ini.Is_Present("General", "PhobosRules")) {
		PhobosChoice = ini.Get_Bool("General", "PhobosRules", false);
	}
}


bool Are_Phobos_Rules(void)
{
	return(Rule != NULL && Rule->PhobosGeneral.IsPhobos());
}


/// <summary>
/// Reads the keys that the object types need while they are read themselves.
/// </summary>
void PhobosGeneralKeys::Read_Before_Types(CCINIClass const & ini)
{
	IsArtImageSwapped = ini.Get_Bool("General", "ArtImageSwap", IsArtImageSwapped);

	static char const * const INSIGNIA_TYPES = "InsigniaTypes";
	for (int index = 0; index < ini.Entry_Count(INSIGNIA_TYPES); index++) {
		std::string const name = ini.Get_String(INSIGNIA_TYPES, ini.Get_Entry(INSIGNIA_TYPES, index));
		if (!name.empty() && std::ranges::none_of(InsigniaTypes, [&](InsigniaTypeEntry const & entry) {return(stricmp(entry.Name.c_str(), name.c_str()) == 0);})) {
			InsigniaTypes.push_back(InsigniaTypeEntry{name, InsigniaSet()});
		}
	}
	for (InsigniaTypeEntry & entry : InsigniaTypes) {
		entry.Pictures.Read(ini, entry.Name.c_str(), "");
	}
}


NetTiming::FramePeriod PhobosGeneralKeys::Custom_Frame_Period(int speed, int frame) const
{
	speed = std::clamp(speed, 0, GAME_SPEEDS - 1);
	CustomSpeedType const & custom = CustomSpeeds[speed];
	bool const is_changed = custom.Interval > 0 && frame % custom.Interval == 0;
	int const own = is_changed ? custom.Changed : custom.Default;
	return(NetTiming::Solo_Game_Speed_Frame_Period(own >= 0 ? own : speed));
}


NetTiming::FramePeriod PhobosGeneralKeys::Custom_Average_Period(int speed) const
{
	int const interval = std::max(CustomSpeeds[std::clamp(speed, 0, GAME_SPEEDS - 1)].Interval, 1);
	return(NetTiming::FramePeriod{Custom_Frame_Period(speed, 0).Nanoseconds + Custom_Frame_Period(speed, 1).Nanoseconds * (interval - 1), (unsigned)interval});
}


int PhobosGeneralKeys::Scheme_Index(char const * name, bool is_shaded, int fallback)
{
	for (int index = 0; index < ColorSchemes.Count(); index++) {
		if ((ColorSchemes[index]->IntensityLevels != 1) == is_shaded && stricmp(ColorSchemes[index]->Name, name) == 0) {
			return(index);
		}
	}
	return(fallback);
}


/// <summary>
/// Reads the keys from a rules file or a map. An absent key keeps its value.
/// </summary>
void PhobosGeneralKeys::Read(CCINIClass const & ini)
{
	static char const * const GENERAL = "General";
	static char const * const AUDIO_VISUAL = "AudioVisual";
	static char const * const CRATE_RULES = "CrateRules";
	static char const * const COMBAT_DAMAGE = "CombatDamage";

	TeamDelaysCounted = Team_Delay_Kind_From_Name(ini.Get_String(GENERAL, "TeamDelays.DynamicType").c_str(), TeamDelaysCounted);
	IsVariablesSavedAtEnd = ini.Get_Bool(GENERAL, "SaveVariablesOnScenarioEnd", IsVariablesSavedAtEnd);
	IsCustomSpeed = ini.Get_Bool(GENERAL, "CustomGS", IsCustomSpeed);
	for (int speed = 0; speed < GAME_SPEEDS; speed++) {
		// The keys count the speeds the other way around, as the slider does.
		int const number = GAME_SPEEDS - 1 - speed;
		std::string const prefix = "CustomGS" + std::to_string(number);
		int const changed = ini.Get_Int(GENERAL, (prefix + ".ChangeDelay").c_str(), -1);
		if (changed >= 0 && changed < GAME_SPEEDS) {
			CustomSpeeds[speed].Changed = GAME_SPEEDS - 1 - changed;
		}
		int const standard = ini.Get_Int(GENERAL, (prefix + ".DefaultDelay").c_str(), -1);
		if (standard >= 0 && standard < GAME_SPEEDS) {
			CustomSpeeds[speed].Default = GAME_SPEEDS - 1 - standard;
		}
		int const interval = ini.Get_Int(GENERAL, (prefix + ".ChangeInterval").c_str(), -1);
		if (interval >= 1) {
			CustomSpeeds[speed].Interval = interval;
		}
	}
	for (int index = 0; index < TEAM_DELAY_COUNTS; index++) {
		char entry[32];
		std::snprintf(entry, sizeof(entry), "TeamDelays.Count%d", index + 1);
		std::array<int, 3> & frames = TeamDelays[index].Frames;
		std::sscanf(ini.Get_String(GENERAL, entry).c_str(), "%d,%d,%d", &frames[0], &frames[1], &frames[2]);
	}
	RecruitableOnLiberate = ini.Get_Int(GENERAL, "SetRecruitableOnLiberate", RecruitableOnLiberate);
	AIChronoSphere = ini.Get_String(GENERAL, "AIChronoSphereSW", AIChronoSphere.c_str());
	AIChronoWarp = ini.Get_String(GENERAL, "AIChronoWarpSW", AIChronoWarp.c_str());
	IsControlledMCVDeployAllowed = ini.Get_Bool(GENERAL, "AllowDeployControlledMCV", IsControlledMCVDeployAllowed);

	IsCrateOnlyOnLand = ini.Get_Bool(CRATE_RULES, "CrateOnlyOnLand", IsCrateOnlyOnLand);
	UnitCrateVehicleCap = ini.Get_Int(CRATE_RULES, "UnitCrateVehicleCap", UnitCrateVehicleCap);
	FreeMCVCredits = ini.Get_Int(CRATE_RULES, "FreeMCV.CreditsThreshold", FreeMCVCredits);
	StorageTiberium = ini.Get_Int(GENERAL, "Storage.TiberiumIndex", StorageTiberium);

	IsInfantryKeepAlive = ini.Get_Bool(GENERAL, "KeepAlive.Infantry", IsInfantryKeepAlive);
	IsUnitKeepAlive = ini.Get_Bool(GENERAL, "KeepAlive.Units", IsUnitKeepAlive);
	IsAircraftKeepAlive = ini.Get_Bool(GENERAL, "KeepAlive.Aircraft", IsAircraftKeepAlive);
	IsBuildingKeepAlive = ini.Get_Bool(GENERAL, "KeepAlive.Buildings", IsBuildingKeepAlive);
	IsDefenseKeepAlive = ini.Get_Bool(GENERAL, "KeepAlive.Defenses", IsDefenseKeepAlive);

	for (char const * key : {"KeepAlive.Infantry", "KeepAlive.Units", "KeepAlive.Aircraft", "KeepAlive.Buildings", "KeepAlive.Defenses"}) {
		IsKeepAliveSet = IsKeepAliveSet || ini.Is_Present(GENERAL, key);
	}

	IsAIFireSale = ini.Get_Bool(GENERAL, "AIFireSale", IsAIFireSale);
	AIFireSaleDelay = ini.Get_Int(GENERAL, "AIFireSaleDelay", AIFireSaleDelay);
	IsAIAllToHunt = ini.Get_Bool(GENERAL, "AIAllToHunt", IsAIAllToHunt);
	IsGatheringOnDeploy = ini.Get_Bool(GENERAL, "GatherWhenMCVDeploy", IsGatheringOnDeploy);

	IsBeaconInSinglePlayer = ini.Get_Bool(GENERAL, "AllowBeaconHotKeyInSinglePlayer", IsBeaconInSinglePlayer);
	IsEarliestBeaconRemoved = ini.Get_Bool(GENERAL, "AutoRemoveEarliestBeacon", IsEarliestBeaconRemoved);

	AdjacentWallDamage = ini.Get_Int(COMBAT_DAMAGE, "AdjacentWallDamage", AdjacentWallDamage);
	IsScatterPrevented = ini.Get_Bool(COMBAT_DAMAGE, "Warhead.PreventScatter", IsScatterPrevented);
	IsControlledInsignificantTarget = ini.Get_Bool(COMBAT_DAMAGE, "AutoTarget.InsignificantWhenMindControlled", IsControlledInsignificantTarget);
	IsBerzerkOnAllies = ini.Get_Bool(COMBAT_DAMAGE, "AllowBerzerkOnAllies", IsBerzerkOnAllies);
	MissionType const berzerk = MissionClass::Mission_From_Name(ini.Get_String(COMBAT_DAMAGE, "BerzerkMission").c_str());
	if (berzerk != MISSION_NONE) {
		BerzerkMission = berzerk;
	}

	AircraftLevelLight = ini.Is_Present(AUDIO_VISUAL, "AircraftLevelLightMultiplier") ? ini.Get_Float(AUDIO_VISUAL, "AircraftLevelLightMultiplier", 1.0) : AircraftLevelLight;
	JumpjetLevelLight = ini.Is_Present(AUDIO_VISUAL, "JumpjetLevelLightMultiplier") ? ini.Get_Float(AUDIO_VISUAL, "JumpjetLevelLightMultiplier", 0.0) : JumpjetLevelLight;
	ChronoSparkleDelay = std::max(1, ini.Get_Int(GENERAL, "ChronoSparkleDisplayDelay", ChronoSparkleDelay));
	ChronoSparklePlaces = Sparkle_Places_From_Names(ini.Get_String(GENERAL, "ChronoSparkleBuildingDisplayPositions").c_str(), ChronoSparklePlaces);
	AnimRemapScheme = ini.Get_String(AUDIO_VISUAL, "AnimRemapDefaultColorScheme", AnimRemapScheme.c_str());
	IronCurtainExtraLight = (int)(ini.Get_Float(AUDIO_VISUAL, "IronCurtain.ExtraTintIntensity", IronCurtainExtraLight / 1000.0) * 1000);
	ForceShieldExtraLight = (int)(ini.Get_Float(AUDIO_VISUAL, "ForceShield.ExtraTintIntensity", ForceShieldExtraLight / 1000.0) * 1000);
	IsBombAtCenter = ini.Get_Bool(COMBAT_DAMAGE, "IvanBombAttachToCenter", IsBombAtCenter);
	PoseDirProduction = ini.Is_Present(AUDIO_VISUAL, "PoseDir.Production") ? ini.Get_Int(AUDIO_VISUAL, "PoseDir.Production", 0) : PoseDirProduction;
	PoseDirField = ini.Is_Present(AUDIO_VISUAL, "PoseDir.Field") ? ini.Get_Int(AUDIO_VISUAL, "PoseDir.Field", 0) : PoseDirField;
	IsColorAdd8Bit = ini.Get_Bool(AUDIO_VISUAL, "ColorAddUse8BitRGB", IsColorAdd8Bit);
	IsRepairCostExact = ini.Get_Bool(GENERAL, "FixRepairStepCost", IsRepairCostExact);
	IsPoweredAnimKilled = ini.Get_Bool(GENERAL, "Temporal.KillPoweredAnim", IsPoweredAnimKilled);
	IsCellDrawerUsed = ini.Get_Bool(AUDIO_VISUAL, "Anim.ShouldUseCellDrawer", IsCellDrawerUsed);

	std::array<float, 3> light;
	if (std::sscanf(ini.Get_String(AUDIO_VISUAL, "VoxelLightSource").c_str(), "%f,%f,%f", &light[0], &light[1], &light[2]) == 3) {
		VoxelLight = light;
	}
	IsVoxelLightFixed = ini.Get_Bool(AUDIO_VISUAL, "UseFixedVoxelLighting", IsVoxelLightFixed);
	Apply_Voxel_Light();

	Read_Banner_Types(ini, BannerTypes);
}


void PhobosGeneralKeys::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(HasPhobosLists);
	stream.Serialize(PhobosChoice);
	stream.Serialize(TeamDelaysCounted);
	for (TeamDelayType & delay : TeamDelays) {
		stream.Serialize(delay);
	}
	stream.Serialize(RecruitableOnLiberate);
	stream.Serialize(AIChronoSphere);
	stream.Serialize(AIChronoWarp);
	stream.Serialize(IsControlledMCVDeployAllowed);
	stream.Serialize(IsCrateOnlyOnLand);
	stream.Serialize(UnitCrateVehicleCap);
	stream.Serialize(FreeMCVCredits);
	stream.Serialize(StorageTiberium);
	stream.Serialize(IsInfantryKeepAlive);
	stream.Serialize(IsUnitKeepAlive);
	stream.Serialize(IsAircraftKeepAlive);
	stream.Serialize(IsBuildingKeepAlive);
	stream.Serialize(IsDefenseKeepAlive);
	stream.Serialize(IsKeepAliveSet);
	stream.Serialize(IsAIFireSale);
	stream.Serialize(AIFireSaleDelay);
	stream.Serialize(IsAIAllToHunt);
	stream.Serialize(IsGatheringOnDeploy);
	stream.Serialize(IsBeaconInSinglePlayer);
	stream.Serialize(IsEarliestBeaconRemoved);
	stream.Serialize(AdjacentWallDamage);
	stream.Serialize(IsScatterPrevented);
	stream.Serialize(IsControlledInsignificantTarget);
	stream.Serialize(IsBerzerkOnAllies);
	stream.Serialize(BerzerkMission);
	stream.Serialize(AircraftLevelLight);
	stream.Serialize(JumpjetLevelLight);
	stream.Serialize(ChronoSparkleDelay);
	stream.Serialize(ChronoSparklePlaces);
	stream.Serialize(AnimRemapScheme);
	stream.Serialize(IronCurtainExtraLight);
	stream.Serialize(ForceShieldExtraLight);
	stream.Serialize(IsBombAtCenter);
	stream.Serialize(PoseDirProduction);
	stream.Serialize(PoseDirField);
	stream.Serialize(IsJumpjetNoWobbles);
	stream.Serialize(JumpjetCrash);
	stream.Serialize(IsColorAdd8Bit);
	stream.Serialize(IsRepairCostExact);
	stream.Serialize(IsPoweredAnimKilled);
	stream.Serialize(IsCellDrawerUsed);
	stream.Serialize(IsArtImageSwapped);
	stream.Serialize(VoxelLight);
	stream.Serialize(IsVoxelLightFixed);
	stream.Serialize(BannerTypes);
	stream.Serialize(IsVariablesSavedAtEnd);
	stream.Serialize(IsCustomSpeed);
	for (CustomSpeedType & custom : CustomSpeeds) {
		stream.Serialize(custom);
	}
	if (stream.Is_Loading()) {
		Apply_Voxel_Light();
	}
}


/// <summary>
/// Turns the light of the voxels to VoxelLightSource, or back to the original's, and drops the pictures drawn in another light.
/// </summary>
void PhobosGeneralKeys::Apply_Voxel_Light(void) const
{
	static bool _is_fixed = false;
	Vector3 const old = VoxelLightSource;
	Set_Voxel_Light_Angle(DefaultLightAngle);
	if (VoxelLight) {
		Vector3 const light((*VoxelLight)[0], (*VoxelLight)[1], (*VoxelLight)[2]);
		if (light * light > 0.0f) {
			VoxelLightSource = Get_Isometric_View_Matrix().Rotate_Vector(Normalize(light));
		}
	}
	if (old.X != VoxelLightSource.X || old.Y != VoxelLightSource.Y || old.Z != VoxelLightSource.Z || _is_fixed != IsVoxelLightFixed) {
		_is_fixed = IsVoxelLightFixed;
		ObjectTypeClass::Clear_Voxel_Indexes();
	}
}


bool PhobosGeneralKeys::Is_Kept_Alive_By(TechnoTypeClass const & type) const
{
	if (type.IsInsignificant || type.IsDontScore) {
		return(false);
	}
	switch (type.RTTI) {
		case RTTI_INFANTRYTYPE: return(IsInfantryKeepAlive);
		case RTTI_UNITTYPE: return(IsUnitKeepAlive);
		case RTTI_AIRCRAFTTYPE: return(IsAircraftKeepAlive);
		case RTTI_BUILDINGTYPE: return(static_cast<BuildingTypeClass const &>(type).BuildCat == BUILDCAT_COMBAT ? IsDefenseKeepAlive : IsBuildingKeepAlive);
		default: return(false);
	}
}
